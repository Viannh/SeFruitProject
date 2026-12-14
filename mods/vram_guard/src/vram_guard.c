/*
 * vram_guard.dll — Standalone D3D12 WDDM Residency & VRAM Reservation Guard for LarpCity
 *
 * Designed specifically to mitigate the 6 GB / 8 GB WDDM heap-eviction FPS collapse (#3789)
 * without touching dxgi.dll / IDXGISwapChain::Present (zero conflict with Menyoo DX12)
 * and without calling unsafe Evict() on in-flight GPU resources.
 *
 * Strategy:
 *   1. Hooks d3d12.dll's Export Address Table (EAT) entry for D3D12CreateDevice before larp.exe
 *      creates its D3D12 device (zero code prologue patching, CFG-safe, Windows version agnostic).
 *   2. On D3D12 device creation:
 *      - Requests local VRAM reservation via IDXGIAdapter3::SetVideoMemoryReservation.
 *      - Patches ID3D12Device/Device1/Device8/Device10 vtable slots for:
 *          * SetResidencyPriority: upgrades HIGH (0xA0010000) -> MAXIMUM (0xC8000000).
 *          * CreateHeap: promotes DEFAULT/L1 heaps that allow RT/DS textures (incl. alias pools)
 *            to D3D12_RESIDENCY_PRIORITY_MAXIMUM immediately on creation.
 *          * CreateCommittedResource / 2 / 3: promotes DEFAULT/L1 RT/DS committed resources
 *            to D3D12_RESIDENCY_PRIORITY_MAXIMUM immediately on creation.
 *   3. Lightweight background watchdog (every 2s, zero game-thread overhead):
 *      - Keeps VRAM reservation refreshed if WDDM adjusts budget.
 *      - Supports Ctrl+F11 hot-reload & immediate status log.
 *      - Logs VRAM usage/budget/shared + promoted counts cleanly to mods\vram_guard\vram_guard.log.
 */

#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID

#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* --------------------------------------------------------------------------
 * Configuration & Global State
 * -------------------------------------------------------------------------- */

typedef struct VramGuardConfig {
    int enabled;
    int upgrade_high_to_maximum;
    int protect_rt_ds_heaps;
    int reserve_vram_mb;       /* 0 = dynamic auto (recommended); >0 = manual MB override */
    int reserve_budget_pct;    /* % of dedicated physical VRAM to reserve in dynamic mode (default 82; 85 aggressive) */
    int pressure_backoff;      /* 1 = automatically reduce reservation under OS RAM or WDDM pressure */
    int log_interval_sec;
} VramGuardConfig;

static HMODULE g_self_module = NULL;
static char g_data_dir[MAX_PATH] = {0};
static char g_ini_path[MAX_PATH] = {0};
static char g_log_path[MAX_PATH] = {0};

static SRWLOCK g_log_lock = SRWLOCK_INIT;
static HANDLE g_log_file = INVALID_HANDLE_VALUE;

static CRITICAL_SECTION g_cfg_lock;
static bool g_cfg_lock_init = false;
static VramGuardConfig g_cfg = { 1, 1, 1, 0, 82, 1, 60 };

static volatile LONG g_shutting_down = 0;
static volatile LONG g_device_hooked = 0;
static HANDLE g_worker_thread = NULL;

/* Dynamic adapter VRAM metadata & WDDM budget change notification */
static UINT64 g_dedicated_vram_bytes = 0;
static UINT64 g_last_wddm_budget = 0;
static HANDLE g_budget_event = NULL;
static DWORD g_budget_cookie = 0;
static bool g_in_pressure_backoff = false;
static ULONGLONG g_pressure_clear_since_ms = 0;

/* EAT Hook state for d3d12.dll!D3D12CreateDevice */
typedef HRESULT (WINAPI *pfn_D3D12CreateDevice)(
    IUnknown *pAdapter,
    D3D_FEATURE_LEVEL MinimumFeatureLevel,
    REFIID riid,
    void **ppDevice);

static HMODULE g_d3d12_mod = NULL;
static uint32_t *g_eat_slot = NULL;
static uint32_t g_orig_eat_rva = 0;
static void *g_eat_trampoline = NULL;
static pfn_D3D12CreateDevice g_orig_D3D12CreateDevice = NULL;

/* COM Device Vtable Hook state */
typedef HRESULT (STDMETHODCALLTYPE *pfn_CreateHeap)(
    ID3D12Device *This,
    const D3D12_HEAP_DESC *desc,
    REFIID riid,
    void **heap);

typedef HRESULT (STDMETHODCALLTYPE *pfn_CreateCommittedResource)(
    ID3D12Device *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC *desc,
    D3D12_RESOURCE_STATES initial_state,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    REFIID riid,
    void **resource);

typedef HRESULT (STDMETHODCALLTYPE *pfn_CreateCommittedResource2)(
    ID3D12Device8 *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC1 *desc,
    D3D12_RESOURCE_STATES initial_resource_state,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    ID3D12ProtectedResourceSession *protected_session,
    REFIID riid_resource,
    void **resource);

typedef HRESULT (STDMETHODCALLTYPE *pfn_CreateCommittedResource3)(
    ID3D12Device10 *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC1 *desc,
    D3D12_BARRIER_LAYOUT initial_layout,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    ID3D12ProtectedResourceSession *protected_session,
    UINT32 castable_formats_count,
    DXGI_FORMAT *castable_formats,
    REFIID riid_resource,
    void **resource);

typedef HRESULT (STDMETHODCALLTYPE *pfn_SetResidencyPriority)(
    ID3D12Device1 *This,
    UINT object_count,
    ID3D12Pageable *const *objects,
    const D3D12_RESIDENCY_PRIORITY *priorities);

static pfn_CreateHeap g_orig_CreateHeap = NULL;
static pfn_CreateCommittedResource g_orig_CreateCommittedResource = NULL;
static pfn_CreateCommittedResource2 g_orig_CreateCommittedResource2 = NULL;
static pfn_CreateCommittedResource3 g_orig_CreateCommittedResource3 = NULL;
static pfn_SetResidencyPriority g_orig_SetResidencyPriority = NULL;
static bool g_dev1_same_this = false;

static void **g_slot_CreateHeap = NULL;
static void **g_slot_CreateCommittedResource = NULL;
static void **g_slot_CreateCommittedResource2 = NULL;
static void **g_slot_CreateCommittedResource3 = NULL;
static void **g_slot_SetResidencyPriority = NULL;

/* Adapter for reservation & telemetry (guarded by SRWLOCK) */
static SRWLOCK g_adapter_lock = SRWLOCK_INIT;
static IDXGIAdapter3 *g_adapter3 = NULL;

/* Atomic telemetry counters */
static volatile LONGLONG g_cnt_heaps_promoted = 0;
static volatile LONGLONG g_cnt_rt_res_promoted = 0;
static volatile LONGLONG g_cnt_high_upgraded = 0;
static volatile LONGLONG g_cnt_promote_fail = 0;

/* --------------------------------------------------------------------------
 * Logging & INI Helpers
 * -------------------------------------------------------------------------- */

static void mod_logf(const char *fmt, ...) {
    if (!g_log_path[0]) return;
    char buf[1024];
    SYSTEMTIME st;
    GetLocalTime(&st);
    int off = snprintf(buf, sizeof(buf), "[%02u:%02u:%02u.%03u] ",
                       st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    if (off < 0) off = 0;
    if ((size_t)off < sizeof(buf)) {
        va_list ap;
        va_start(ap, fmt);
        int n = vsnprintf(buf + off, sizeof(buf) - (size_t)off, fmt, ap);
        va_end(ap);
        if (n > 0) off += n;
    }
    if ((size_t)off >= sizeof(buf) - 2u) {
        off = (int)(sizeof(buf) - 2u);
    }
    buf[off++] = '\n';

    AcquireSRWLockExclusive(&g_log_lock);
    if (g_log_file == INVALID_HANDLE_VALUE) {
        g_log_file = CreateFileA(
            g_log_path, FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    }
    if (g_log_file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(g_log_file, buf, (DWORD)off, &written, NULL);
    }
    ReleaseSRWLockExclusive(&g_log_lock);
}

static char *trim_ws(char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                       s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
    return s;
}

static int clampi(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void init_paths(void) {
    char mod_path[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameA(g_self_module, mod_path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        snprintf(g_data_dir, sizeof(g_data_dir), "mods\\vram_guard");
    } else {
        char *slash = strrchr(mod_path, '\\');
        if (slash) {
            *slash = '\0';
            snprintf(g_data_dir, sizeof(g_data_dir), "%s\\vram_guard", mod_path);
        } else {
            snprintf(g_data_dir, sizeof(g_data_dir), "vram_guard");
        }
    }
    CreateDirectoryA(g_data_dir, NULL);
    snprintf(g_ini_path, sizeof(g_ini_path), "%s\\vram_guard.ini", g_data_dir);
    snprintf(g_log_path, sizeof(g_log_path), "%s\\vram_guard.log", g_data_dir);
}

static void load_ini(void) {
    VramGuardConfig c = { 1, 1, 1, 0, 82, 1, 60 };
    /* Optional launcher hint for <= 6 GB GPUs */
    char env_aggr[16] = {0};
    if (GetEnvironmentVariableA("SEFRUIT_VRAM_GUARD_AGGRESSIVE", env_aggr, sizeof(env_aggr)) > 0 &&
        (env_aggr[0] == '1' || env_aggr[0] == 'y' || env_aggr[0] == 'Y')) {
        c.reserve_budget_pct = 85;
    }
    HANDLE f = CreateFileA(
        g_ini_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER li;
        if (GetFileSizeEx(f, &li) && li.QuadPart > 0 && li.QuadPart <= 1024LL * 1024LL) {
            size_t sz = (size_t)li.QuadPart;
            char *buf = (char *)HeapAlloc(GetProcessHeap(), 0, sz + 1u);
            if (buf) {
                DWORD got = 0;
                if (ReadFile(f, buf, (DWORD)sz, &got, NULL)) {
                    buf[got] = '\0';
                    char *cur = buf;
                    if (got >= 3 && (uint8_t)cur[0] == 0xEF &&
                        (uint8_t)cur[1] == 0xBB && (uint8_t)cur[2] == 0xBF) {
                        cur += 3;
                    }
                    while (*cur) {
                        char *nl = strchr(cur, '\n');
                        if (nl) *nl = '\0';
                        char *line = trim_ws(cur);
                        if (line[0] && line[0] != ';' && line[0] != '#' && line[0] != '[') {
                            char *eq = strchr(line, '=');
                            if (eq) {
                                *eq = '\0';
                                char *k = trim_ws(line);
                                char *v = trim_ws(eq + 1);
                                if (_stricmp(k, "enabled") == 0) c.enabled = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "upgrade_high_to_maximum") == 0) c.upgrade_high_to_maximum = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "protect_rt_ds_heaps") == 0) c.protect_rt_ds_heaps = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "reserve_vram_mb") == 0) {
                                    if (_stricmp(v, "auto") == 0) c.reserve_vram_mb = 0;
                                    else c.reserve_vram_mb = clampi(atoi(v), 0, 32768);
                                }
                                else if (_stricmp(k, "reserve_budget_pct") == 0) c.reserve_budget_pct = clampi(atoi(v), 50, 92);
                                else if (_stricmp(k, "pressure_backoff") == 0) c.pressure_backoff = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "log_interval_sec") == 0) c.log_interval_sec = clampi(atoi(v), 0, 600);
                            }
                        }
                        if (!nl) break;
                        cur = nl + 1;
                    }
                }
                HeapFree(GetProcessHeap(), 0, buf);
            }
        }
        CloseHandle(f);
    }

    if (g_cfg_lock_init) EnterCriticalSection(&g_cfg_lock);
    g_cfg = c;
    if (g_cfg_lock_init) LeaveCriticalSection(&g_cfg_lock);
}

static VramGuardConfig get_cfg(void) {
    VramGuardConfig c;
    if (g_cfg_lock_init) EnterCriticalSection(&g_cfg_lock);
    c = g_cfg;
    if (g_cfg_lock_init) LeaveCriticalSection(&g_cfg_lock);
    return c;
}

/* --------------------------------------------------------------------------
 * Safe Local VRAM Check & Residency Promotion
 * -------------------------------------------------------------------------- */

static bool is_local_vram_heap(const D3D12_HEAP_PROPERTIES *props) {
    if (!props) return false;
    if (props->Type == D3D12_HEAP_TYPE_DEFAULT) return true;
    if (props->Type == D3D12_HEAP_TYPE_CUSTOM &&
        props->MemoryPoolPreference == D3D12_MEMORY_POOL_L1) {
        return true;
    }
    return false;
}

static void promote_pageable_max(ID3D12Device *dev, IUnknown *obj, bool is_heap) {
    if (!dev || !obj || !g_orig_SetResidencyPriority) return;

    ID3D12Pageable *pageable = NULL;
    if (FAILED(IUnknown_QueryInterface(obj, &IID_ID3D12Pageable, (void **)&pageable)) || !pageable) {
        return;
    }

    ID3D12Device1 *dev1 = NULL;
    bool need_release_dev1 = false;
    if (g_dev1_same_this) {
        dev1 = (ID3D12Device1 *)dev;
    } else {
        if (SUCCEEDED(IUnknown_QueryInterface((IUnknown *)dev, &IID_ID3D12Device1, (void **)&dev1)) && dev1) {
            need_release_dev1 = true;
        }
    }

    if (dev1) {
        D3D12_RESIDENCY_PRIORITY prio = D3D12_RESIDENCY_PRIORITY_MAXIMUM;
        HRESULT hr = g_orig_SetResidencyPriority(dev1, 1u, &pageable, &prio);
        if (SUCCEEDED(hr)) {
            if (is_heap) InterlockedIncrement64(&g_cnt_heaps_promoted);
            else InterlockedIncrement64(&g_cnt_rt_res_promoted);
        } else {
            InterlockedIncrement64(&g_cnt_promote_fail);
        }
        if (need_release_dev1) ID3D12Device1_Release(dev1);
    }

    ID3D12Pageable_Release(pageable);
}

/* --------------------------------------------------------------------------
 * ID3D12Device COM Vtable Detours
 * -------------------------------------------------------------------------- */

static HRESULT STDMETHODCALLTYPE hook_CreateHeap(
    ID3D12Device *This,
    const D3D12_HEAP_DESC *desc,
    REFIID riid,
    void **heap)
{
    HRESULT hr = g_orig_CreateHeap(This, desc, riid, heap);
    if (SUCCEEDED(hr) && heap && *heap && desc) {
        VramGuardConfig cfg = get_cfg();
        if (cfg.enabled && cfg.protect_rt_ds_heaps &&
            is_local_vram_heap(&desc->Properties) &&
            (desc->Flags & D3D12_HEAP_FLAG_DENY_RT_DS_TEXTURES) == 0) {
            promote_pageable_max(This, (IUnknown *)(*heap), true);
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_CreateCommittedResource(
    ID3D12Device *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC *desc,
    D3D12_RESOURCE_STATES initial_state,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    REFIID riid,
    void **resource)
{
    HRESULT hr = g_orig_CreateCommittedResource(
        This, heap_properties, heap_flags, desc,
        initial_state, optimized_clear_value, riid, resource);
    if (SUCCEEDED(hr) && resource && *resource && desc) {
        VramGuardConfig cfg = get_cfg();
        if (cfg.enabled && cfg.protect_rt_ds_heaps &&
            is_local_vram_heap(heap_properties) &&
            (desc->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET |
                            D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) != 0) {
            promote_pageable_max(This, (IUnknown *)(*resource), false);
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_CreateCommittedResource2(
    ID3D12Device8 *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC1 *desc,
    D3D12_RESOURCE_STATES initial_resource_state,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    ID3D12ProtectedResourceSession *protected_session,
    REFIID riid_resource,
    void **resource)
{
    HRESULT hr = g_orig_CreateCommittedResource2(
        This, heap_properties, heap_flags, desc, initial_resource_state,
        optimized_clear_value, protected_session, riid_resource, resource);
    if (SUCCEEDED(hr) && resource && *resource && desc) {
        VramGuardConfig cfg = get_cfg();
        if (cfg.enabled && cfg.protect_rt_ds_heaps &&
            is_local_vram_heap(heap_properties) &&
            (desc->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET |
                            D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) != 0) {
            promote_pageable_max((ID3D12Device *)This, (IUnknown *)(*resource), false);
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_CreateCommittedResource3(
    ID3D12Device10 *This,
    const D3D12_HEAP_PROPERTIES *heap_properties,
    D3D12_HEAP_FLAGS heap_flags,
    const D3D12_RESOURCE_DESC1 *desc,
    D3D12_BARRIER_LAYOUT initial_layout,
    const D3D12_CLEAR_VALUE *optimized_clear_value,
    ID3D12ProtectedResourceSession *protected_session,
    UINT32 castable_formats_count,
    DXGI_FORMAT *castable_formats,
    REFIID riid_resource,
    void **resource)
{
    HRESULT hr = g_orig_CreateCommittedResource3(
        This, heap_properties, heap_flags, desc, initial_layout,
        optimized_clear_value, protected_session,
        castable_formats_count, castable_formats, riid_resource, resource);
    if (SUCCEEDED(hr) && resource && *resource && desc) {
        VramGuardConfig cfg = get_cfg();
        if (cfg.enabled && cfg.protect_rt_ds_heaps &&
            is_local_vram_heap(heap_properties) &&
            (desc->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET |
                            D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) != 0) {
            promote_pageable_max((ID3D12Device *)This, (IUnknown *)(*resource), false);
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_SetResidencyPriority(
    ID3D12Device1 *This,
    UINT object_count,
    ID3D12Pageable *const *objects,
    const D3D12_RESIDENCY_PRIORITY *priorities)
{
    VramGuardConfig cfg = get_cfg();
    if (!cfg.enabled || !cfg.upgrade_high_to_maximum || object_count == 0 || !priorities) {
        return g_orig_SetResidencyPriority(This, object_count, objects, priorities);
    }

    UINT upgrades = 0;
    for (UINT i = 0; i < object_count; ++i) {
        if (priorities[i] == D3D12_RESIDENCY_PRIORITY_HIGH) {
            ++upgrades;
        }
    }
    if (upgrades == 0) {
        return g_orig_SetResidencyPriority(This, object_count, objects, priorities);
    }

    D3D12_RESIDENCY_PRIORITY stack_buf[64];
    D3D12_RESIDENCY_PRIORITY *mod = stack_buf;
    if (object_count > 64u) {
        mod = (D3D12_RESIDENCY_PRIORITY *)HeapAlloc(
            GetProcessHeap(), 0, (size_t)object_count * sizeof(D3D12_RESIDENCY_PRIORITY));
        if (!mod) {
            return g_orig_SetResidencyPriority(This, object_count, objects, priorities);
        }
    }

    for (UINT i = 0; i < object_count; ++i) {
        mod[i] = (priorities[i] == D3D12_RESIDENCY_PRIORITY_HIGH)
                     ? D3D12_RESIDENCY_PRIORITY_MAXIMUM
                     : priorities[i];
    }

    HRESULT hr = g_orig_SetResidencyPriority(This, object_count, objects, mod);
    if (SUCCEEDED(hr)) {
        InterlockedAdd64(&g_cnt_high_upgraded, (LONGLONG)upgrades);
    }
    if (mod != stack_buf) {
        HeapFree(GetProcessHeap(), 0, mod);
    }
    return hr;
}

/* --------------------------------------------------------------------------
 * Vtable Patching & IDXGIAdapter3 Reservation Helpers
 * -------------------------------------------------------------------------- */

static bool patch_vtable_slot(void **slot, void *new_fn, void **out_orig) {
    if (!slot || !new_fn) return false;
    DWORD old_prot = 0;
    if (!VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &old_prot)) {
        return false;
    }
    void *prev = InterlockedExchangePointer(slot, new_fn);
    if (out_orig) *out_orig = prev;
    VirtualProtect(slot, sizeof(void *), old_prot, &old_prot);
    return true;
}

static bool system_memory_under_pressure(DWORD *out_ram_pct, UINT64 *out_avail_mb) {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (!GlobalMemoryStatusEx(&ms)) return false;
    UINT64 avail_phys_mb = ms.ullAvailPhys / (1024ULL * 1024ULL);
    UINT64 avail_page_mb = ms.ullAvailPageFile / (1024ULL * 1024ULL);
    if (out_ram_pct) *out_ram_pct = ms.dwMemoryLoad;
    if (out_avail_mb) *out_avail_mb = avail_phys_mb;
    return (ms.dwMemoryLoad >= 92u) || (avail_phys_mb < 1536ULL) || (avail_page_mb < 1536ULL);
}

static void apply_vram_reservation(bool log_detail) {
    VramGuardConfig cfg = get_cfg();
    if (!cfg.enabled) return;

    AcquireSRWLockShared(&g_adapter_lock);
    IDXGIAdapter3 *a3 = g_adapter3;
    if (a3) IDXGIAdapter3_AddRef(a3);
    ReleaseSRWLockShared(&g_adapter_lock);

    if (!a3) return;

    DXGI_QUERY_VIDEO_MEMORY_INFO local_info;
    memset(&local_info, 0, sizeof(local_info));
    HRESULT hr_q = IDXGIAdapter3_QueryVideoMemoryInfo(
        a3, 0u, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local_info);
    if (SUCCEEDED(hr_q)) {
        ULONGLONG now_ms = GetTickCount64();
        DWORD ram_pct = 0;
        UINT64 avail_ram_mb = 0;
        bool sys_press = cfg.pressure_backoff && system_memory_under_pressure(&ram_pct, &avail_ram_mb);
        bool budget_drop = cfg.pressure_backoff && g_last_wddm_budget > 0 &&
                           (local_info.Budget + (192ULL * 1024ULL * 1024ULL) < g_last_wddm_budget);
        bool vram_crit = cfg.pressure_backoff && local_info.Budget > 0 &&
                         (local_info.CurrentUsage * 100ULL >= local_info.Budget * 96ULL);
        g_last_wddm_budget = local_info.Budget;

        if (sys_press || budget_drop || vram_crit) {
            if (!g_in_pressure_backoff) {
                g_in_pressure_backoff = true;
                log_detail = true;
                mod_logf("Memory pressure detected (sys_ram=%lu%% avail=%lluMB vram=%llu/%lluMB budget_drop=%d): stepping down VRAM reservation",
                         (unsigned long)ram_pct,
                         (unsigned long long)avail_ram_mb,
                         (unsigned long long)(local_info.CurrentUsage / (1024ULL * 1024ULL)),
                         (unsigned long long)(local_info.Budget / (1024ULL * 1024ULL)),
                         budget_drop ? 1 : 0);
            }
            g_pressure_clear_since_ms = 0;
        } else if (g_in_pressure_backoff) {
            bool vram_safe = (local_info.Budget == 0) ||
                             (local_info.CurrentUsage * 100ULL <= local_info.Budget * 86ULL);
            bool ram_safe = (ram_pct <= 85u);
            if (vram_safe && ram_safe) {
                if (g_pressure_clear_since_ms == 0) {
                    g_pressure_clear_since_ms = now_ms;
                } else if (now_ms - g_pressure_clear_since_ms >= 10000ULL) {
                    g_in_pressure_backoff = false;
                    g_pressure_clear_since_ms = 0;
                    log_detail = true;
                    mod_logf("Memory pressure cleared: restoring full dynamic VRAM reservation");
                }
            } else {
                g_pressure_clear_since_ms = 0;
            }
        }

        /* Compute target reservation:
         * - reserve_vram_mb == 0 (auto): 80-85% of dedicated physical VRAM (capped to 92% of WDDM budget & AvailableForReservation)
         * - reserve_vram_mb > 0: explicit MB target (still capped to AvailableForReservation)
         */
        UINT64 base_bytes = (g_dedicated_vram_bytes > 0) ? g_dedicated_vram_bytes : local_info.Budget;
        UINT64 want = 0;
        if (cfg.reserve_vram_mb > 0) {
            want = (UINT64)cfg.reserve_vram_mb * 1024ULL * 1024ULL;
        } else {
            want = (base_bytes * (UINT64)cfg.reserve_budget_pct) / 100ULL;
            if (local_info.Budget > 0) {
                UINT64 budget_cap = (local_info.Budget * 92ULL) / 100ULL;
                if (want > budget_cap) want = budget_cap;
            }
        }

        /* Under memory pressure, step reservation down by 18% to give OS/DWM/streaming breathing room */
        UINT64 target = g_in_pressure_backoff ? ((want * 82ULL) / 100ULL) : want;
        if (local_info.AvailableForReservation > 0 && target > local_info.AvailableForReservation) {
            target = local_info.AvailableForReservation;
        }
        /* Align to 16 MiB granularity to avoid noisy micro-updates */
        target &= ~((16ULL * 1024ULL * 1024ULL) - 1ULL);

        if (target > 0 && local_info.CurrentReservation != target) {
            HRESULT hr_r = IDXGIAdapter3_SetVideoMemoryReservation(
                a3, 0u, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, target);
            if (log_detail) {
                mod_logf("Dynamic VRAM reservation: target=%llu MB (phys=%llu MB, pct=%d%%, backoff=%d, avail=%llu MB, budget=%llu MB, used=%llu MB) -> hr=0x%08lX",
                         (unsigned long long)(target / (1024ULL * 1024ULL)),
                         (unsigned long long)(g_dedicated_vram_bytes / (1024ULL * 1024ULL)),
                         cfg.reserve_budget_pct,
                         g_in_pressure_backoff ? 1 : 0,
                         (unsigned long long)(local_info.AvailableForReservation / (1024ULL * 1024ULL)),
                         (unsigned long long)(local_info.Budget / (1024ULL * 1024ULL)),
                         (unsigned long long)(local_info.CurrentUsage / (1024ULL * 1024ULL)),
                         (unsigned long)hr_r);
            }
        } else if (log_detail) {
            mod_logf("Dynamic VRAM reservation active: cur=%llu MB (phys=%llu MB, backoff=%d, avail=%llu MB, budget=%llu MB, used=%llu MB)",
                     (unsigned long long)(local_info.CurrentReservation / (1024ULL * 1024ULL)),
                     (unsigned long long)(g_dedicated_vram_bytes / (1024ULL * 1024ULL)),
                     g_in_pressure_backoff ? 1 : 0,
                     (unsigned long long)(local_info.AvailableForReservation / (1024ULL * 1024ULL)),
                     (unsigned long long)(local_info.Budget / (1024ULL * 1024ULL)),
                     (unsigned long long)(local_info.CurrentUsage / (1024ULL * 1024ULL)));
        }
    }

    IDXGIAdapter3_Release(a3);
}

static void hook_d3d12_device(IUnknown *adapter_unk, IUnknown *dev_unk) {
    if (!dev_unk) return;
    if (InterlockedCompareExchange(&g_device_hooked, 1, 0) != 0) return;

    /* Capture IDXGIAdapter3, read physical VRAM & register WDDM budget change callback event */
    if (adapter_unk) {
        IDXGIAdapter3 *a3 = NULL;
        if (SUCCEEDED(IUnknown_QueryInterface(adapter_unk, &IID_IDXGIAdapter3, (void **)&a3)) && a3) {
            DXGI_ADAPTER_DESC1 adesc;
            memset(&adesc, 0, sizeof(adesc));
            if (SUCCEEDED(IDXGIAdapter3_GetDesc1(a3, &adesc))) {
                g_dedicated_vram_bytes = (UINT64)adesc.DedicatedVideoMemory;
                mod_logf("Adapter detected: DedicatedVRAM=%llu MB SharedSysMem=%llu MB VendorId=0x%04X",
                         (unsigned long long)(g_dedicated_vram_bytes / (1024ULL * 1024ULL)),
                         (unsigned long long)((UINT64)adesc.SharedSystemMemory / (1024ULL * 1024ULL)),
                         (unsigned)adesc.VendorId);
            }
            if (!g_budget_event) {
                g_budget_event = CreateEventA(NULL, FALSE, FALSE, NULL);
            }
            if (g_budget_event) {
                DWORD cookie = 0;
                HRESULT hr_ev = IDXGIAdapter3_RegisterVideoMemoryBudgetChangeNotificationEvent(
                    a3, g_budget_event, &cookie);
                if (SUCCEEDED(hr_ev)) {
                    g_budget_cookie = cookie;
                    mod_logf("WDDM budget change notification registered (cookie=%lu)", (unsigned long)cookie);
                }
            }
            AcquireSRWLockExclusive(&g_adapter_lock);
            if (g_adapter3) IDXGIAdapter3_Release(g_adapter3);
            g_adapter3 = a3;
            ReleaseSRWLockExclusive(&g_adapter_lock);
            apply_vram_reservation(true);
        }
    }

    ID3D12Device *dev0 = NULL;
    ID3D12Device1 *dev1 = NULL;
    if (FAILED(IUnknown_QueryInterface(dev_unk, &IID_ID3D12Device, (void **)&dev0)) || !dev0) {
        mod_logf("WARNING: QueryInterface(ID3D12Device) failed on created device");
        InterlockedExchange(&g_device_hooked, 0);
        return;
    }

    bool ok_res = false, ok_heap = false, ok_cr = false, ok_cr2 = false, ok_cr3 = false;

    if (SUCCEEDED(IUnknown_QueryInterface(dev_unk, &IID_ID3D12Device1, (void **)&dev1)) && dev1) {
        g_dev1_same_this = ((void *)dev1 == (void *)dev0);
        /* Hook SetResidencyPriority FIRST so Create* hooks have g_orig_SetResidencyPriority ready */
        void **slot_srp = (void **)(uintptr_t)&dev1->lpVtbl->SetResidencyPriority;
        void *orig_srp = NULL;
        if (patch_vtable_slot(slot_srp, (void *)hook_SetResidencyPriority, &orig_srp)) {
            g_orig_SetResidencyPriority = (pfn_SetResidencyPriority)orig_srp;
            g_slot_SetResidencyPriority = slot_srp;
            ok_res = true;
        }
        ID3D12Device1_Release(dev1);
    }

    if (ok_res) {
        void **slot_ch = (void **)(uintptr_t)&dev0->lpVtbl->CreateHeap;
        void *orig_ch = NULL;
        if (patch_vtable_slot(slot_ch, (void *)hook_CreateHeap, &orig_ch)) {
            g_orig_CreateHeap = (pfn_CreateHeap)orig_ch;
            g_slot_CreateHeap = slot_ch;
            ok_heap = true;
        }

        void **slot_ccr = (void **)(uintptr_t)&dev0->lpVtbl->CreateCommittedResource;
        void *orig_ccr = NULL;
        if (patch_vtable_slot(slot_ccr, (void *)hook_CreateCommittedResource, &orig_ccr)) {
            g_orig_CreateCommittedResource = (pfn_CreateCommittedResource)orig_ccr;
            g_slot_CreateCommittedResource = slot_ccr;
            ok_cr = true;
        }

        ID3D12Device8 *dev8 = NULL;
        if (SUCCEEDED(IUnknown_QueryInterface(dev_unk, &IID_ID3D12Device8, (void **)&dev8)) && dev8) {
            void **slot_ccr2 = (void **)(uintptr_t)&dev8->lpVtbl->CreateCommittedResource2;
            void *orig_ccr2 = NULL;
            if (patch_vtable_slot(slot_ccr2, (void *)hook_CreateCommittedResource2, &orig_ccr2)) {
                g_orig_CreateCommittedResource2 = (pfn_CreateCommittedResource2)orig_ccr2;
                g_slot_CreateCommittedResource2 = slot_ccr2;
                ok_cr2 = true;
            }
            ID3D12Device8_Release(dev8);
        }

        ID3D12Device10 *dev10 = NULL;
        if (SUCCEEDED(IUnknown_QueryInterface(dev_unk, &IID_ID3D12Device10, (void **)&dev10)) && dev10) {
            void **slot_ccr3 = (void **)(uintptr_t)&dev10->lpVtbl->CreateCommittedResource3;
            void *orig_ccr3 = NULL;
            if (patch_vtable_slot(slot_ccr3, (void *)hook_CreateCommittedResource3, &orig_ccr3)) {
                g_orig_CreateCommittedResource3 = (pfn_CreateCommittedResource3)orig_ccr3;
                g_slot_CreateCommittedResource3 = slot_ccr3;
                ok_cr3 = true;
            }
            ID3D12Device10_Release(dev10);
        }
    }

    ID3D12Device_Release(dev0);
    mod_logf("D3D12 device vtable hooks installed: SetResidencyPriority=%d CreateHeap=%d CreateCommitted=%d CreateCommitted2=%d CreateCommitted3=%d same_this=%d",
             ok_res ? 1 : 0, ok_heap ? 1 : 0, ok_cr ? 1 : 0, ok_cr2 ? 1 : 0, ok_cr3 ? 1 : 0,
             g_dev1_same_this ? 1 : 0);
}

static HRESULT WINAPI hook_D3D12CreateDevice(
    IUnknown *pAdapter,
    D3D_FEATURE_LEVEL MinimumFeatureLevel,
    REFIID riid,
    void **ppDevice)
{
    HRESULT hr = g_orig_D3D12CreateDevice(pAdapter, MinimumFeatureLevel, riid, ppDevice);
    if (SUCCEEDED(hr) && ppDevice && *ppDevice) {
        mod_logf("D3D12CreateDevice intercepted: adapter=%p fl=0x%X dev=%p",
                 (void *)pAdapter, (unsigned)MinimumFeatureLevel, *ppDevice);
        hook_d3d12_device(pAdapter, (IUnknown *)(*ppDevice));
    }
    return hr;
}

/* --------------------------------------------------------------------------
 * PE Export Address Table (EAT) Hook for d3d12.dll!D3D12CreateDevice
 * -------------------------------------------------------------------------- */

static void *alloc_near_above(uintptr_t base, size_t size) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t gran = si.dwAllocationGranularity ? (uintptr_t)si.dwAllocationGranularity : 0x10000ULL;
    uintptr_t addr = (base + gran) & ~(gran - 1u);
    uintptr_t max_addr = base + 0x7FFF0000ULL;

    while (addr < max_addr) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi)) == 0) break;
        if (mbi.State == MEM_FREE) {
            uintptr_t r_start = (uintptr_t)mbi.BaseAddress;
            uintptr_t r_end = r_start + mbi.RegionSize;
            uintptr_t cand = (r_start + gran - 1u) & ~(gran - 1u);
            if (cand <= base) cand = (base + gran) & ~(gran - 1u);
            if (cand + size <= r_end && cand < max_addr) {
                void *p = VirtualAlloc(
                    (LPVOID)cand, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
                if (p) return p;
            }
        }
        uintptr_t next = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (next <= addr) break;
        addr = next;
    }
    return NULL;
}

static bool install_d3d12_eat_hook(void) {
    HMODULE h = LoadLibraryA("d3d12.dll");
    if (!h) {
        mod_logf("ERROR: LoadLibraryA(d3d12.dll) failed (err=%lu)", GetLastError());
        return false;
    }
    g_d3d12_mod = h;

    uintptr_t base = (uintptr_t)h;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + (uintptr_t)dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    const IMAGE_DATA_DIRECTORY *exp_dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (exp_dir->VirtualAddress == 0 || exp_dir->Size == 0) return false;

    const IMAGE_EXPORT_DIRECTORY *exp = (const IMAGE_EXPORT_DIRECTORY *)(base + exp_dir->VirtualAddress);
    uint32_t *funcs = (uint32_t *)(base + exp->AddressOfFunctions);
    const uint32_t *names = (const uint32_t *)(base + exp->AddressOfNames);
    const uint16_t *ords  = (const uint16_t *)(base + exp->AddressOfNameOrdinals);

    uint32_t target_ord = UINT32_MAX;
    for (uint32_t i = 0; i < exp->NumberOfNames; ++i) {
        const char *nm = (const char *)(base + names[i]);
        if (strcmp(nm, "D3D12CreateDevice") == 0) {
            target_ord = ords[i];
            break;
        }
    }
    if (target_ord == UINT32_MAX || target_ord >= exp->NumberOfFunctions) {
        mod_logf("ERROR: D3D12CreateDevice not found in d3d12.dll EAT");
        return false;
    }

    uint32_t orig_rva = funcs[target_ord];
    if (orig_rva >= exp_dir->VirtualAddress &&
        orig_rva < exp_dir->VirtualAddress + exp_dir->Size) {
        mod_logf("ERROR: D3D12CreateDevice is a forwarded export (unexpected)");
        return false;
    }

    void *tramp = alloc_near_above(base, 64u);
    if (!tramp) {
        mod_logf("ERROR: alloc_near_above failed above d3d12.dll base=0x%llX",
                 (unsigned long long)base);
        return false;
    }

    /* Emit 14-byte x64 absolute jump: FF 25 00 00 00 00 <8-byte addr> */
    uint8_t *code = (uint8_t *)tramp;
    uint64_t dest = (uint64_t)(uintptr_t)hook_D3D12CreateDevice;
    code[0] = 0xFF;
    code[1] = 0x25;
    code[2] = 0x00;
    code[3] = 0x00;
    code[4] = 0x00;
    code[5] = 0x00;
    memcpy(code + 6, &dest, 8);

    DWORD old_prot = 0;
    if (!VirtualProtect(tramp, 64u, PAGE_EXECUTE_READ, &old_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), tramp, 16u);

    uint32_t new_rva = (uint32_t)((uintptr_t)tramp - base);
    g_orig_D3D12CreateDevice = (pfn_D3D12CreateDevice)(base + orig_rva);
    g_eat_trampoline = tramp;
    g_orig_eat_rva = orig_rva;
    g_eat_slot = &funcs[target_ord];

    if (!VirtualProtect(g_eat_slot, sizeof(uint32_t), PAGE_READWRITE, &old_prot)) {
        mod_logf("ERROR: VirtualProtect on d3d12 EAT failed (err=%lu)", GetLastError());
        return false;
    }
    *g_eat_slot = new_rva;
    VirtualProtect(g_eat_slot, sizeof(uint32_t), old_prot, &old_prot);

    mod_logf("EAT hook installed cleanly on d3d12.dll!D3D12CreateDevice (base=0x%llX orig_rva=0x%X new_rva=0x%X)",
             (unsigned long long)base, orig_rva, new_rva);
    return true;
}

/* --------------------------------------------------------------------------
 * Background Watchdog & Hotkey Thread (Zero Game-Thread Overhead)
 * -------------------------------------------------------------------------- */

static bool is_our_window_foreground(void) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static void log_vram_status(const char *tag) {
    AcquireSRWLockShared(&g_adapter_lock);
    IDXGIAdapter3 *a3 = g_adapter3;
    if (a3) IDXGIAdapter3_AddRef(a3);
    ReleaseSRWLockShared(&g_adapter_lock);

    LONGLONG hp = InterlockedCompareExchange64(&g_cnt_heaps_promoted, 0, 0);
    LONGLONG rp = InterlockedCompareExchange64(&g_cnt_rt_res_promoted, 0, 0);
    LONGLONG hu = InterlockedCompareExchange64(&g_cnt_high_upgraded, 0, 0);
    LONGLONG fl = InterlockedCompareExchange64(&g_cnt_promote_fail, 0, 0);

    if (!a3) {
        mod_logf("%s: adapter=pending rt_heaps_max=%lld rt_res_max=%lld high_to_max=%lld fail=%lld",
                 tag, (long long)hp, (long long)rp, (long long)hu, (long long)fl);
        return;
    }

    DXGI_QUERY_VIDEO_MEMORY_INFO loc, shr;
    memset(&loc, 0, sizeof(loc));
    memset(&shr, 0, sizeof(shr));
    HRESULT hr1 = IDXGIAdapter3_QueryVideoMemoryInfo(a3, 0u, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &loc);
    HRESULT hr2 = IDXGIAdapter3_QueryVideoMemoryInfo(a3, 0u, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &shr);
    IDXGIAdapter3_Release(a3);

    if (SUCCEEDED(hr1)) {
        UINT64 used_mb = loc.CurrentUsage / (1024ULL * 1024ULL);
        UINT64 bud_mb  = loc.Budget / (1024ULL * 1024ULL);
        UINT64 res_mb  = loc.CurrentReservation / (1024ULL * 1024ULL);
        UINT64 shr_mb  = SUCCEEDED(hr2) ? (shr.CurrentUsage / (1024ULL * 1024ULL)) : 0ULL;
        mod_logf("%s: vram=%llu/%llu MB (reserved=%llu MB) shared=%llu MB | rt_heaps_max=%lld rt_res_max=%lld high_to_max=%lld fail=%lld",
                 tag,
                 (unsigned long long)used_mb, (unsigned long long)bud_mb,
                 (unsigned long long)res_mb, (unsigned long long)shr_mb,
                 (long long)hp, (long long)rp, (long long)hu, (long long)fl);
    }
}

static DWORD WINAPI worker_main(LPVOID param) {
    (void)param;
    load_ini();
    VramGuardConfig cfg = get_cfg();
    mod_logf("vram_guard.dll v2.0 initializing (data_dir=%s)", g_data_dir);
    mod_logf("Config: enabled=%d upgrade_high_to_max=%d protect_rt_ds=%d reserve_vram_mb=%d(0=auto) reserve_budget_pct=%d%% pressure_backoff=%d log_interval_sec=%d",
             cfg.enabled, cfg.upgrade_high_to_maximum, cfg.protect_rt_ds_heaps,
             cfg.reserve_vram_mb, cfg.reserve_budget_pct, cfg.pressure_backoff, cfg.log_interval_sec);

    if (!install_d3d12_eat_hook()) {
        mod_logf("vram_guard.dll exiting worker: EAT hook setup failed");
        return 0;
    }

    ULONGLONG last_reserve_ms = GetTickCount64();
    ULONGLONG last_log_ms = last_reserve_ms;
    ULONGLONG last_warn_ms = 0;
    bool prev_f11 = false;

    while (InterlockedCompareExchange(&g_shutting_down, 0, 0) == 0) {
        bool budget_signaled = false;
        if (g_budget_event) {
            DWORD w = WaitForSingleObject(g_budget_event, 250u);
            budget_signaled = (w == WAIT_OBJECT_0);
        } else {
            Sleep(250);
        }
        if (InterlockedCompareExchange(&g_shutting_down, 0, 0) != 0) break;

        if (budget_signaled) {
            apply_vram_reservation(true);
            last_reserve_ms = GetTickCount64();
        }

        /* Hotkey Ctrl+F11: reload INI, refresh reservation & log live VRAM stats */
        bool f11 = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
        if (f11 && !prev_f11 && is_our_window_foreground()) {
            bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
            if (ctrl) {
                load_ini();
                apply_vram_reservation(true);
                log_vram_status("Hotkey Ctrl+F11");
            }
        }
        prev_f11 = f11;

        ULONGLONG now = GetTickCount64();
        cfg = get_cfg();

        /* Every 5s: keep reservation topped up & warn on >=92% WDDM budget pressure */
        if (now - last_reserve_ms >= 5000ULL) {
            last_reserve_ms = now;
            apply_vram_reservation(false);

            AcquireSRWLockShared(&g_adapter_lock);
            IDXGIAdapter3 *a3 = g_adapter3;
            if (a3) IDXGIAdapter3_AddRef(a3);
            ReleaseSRWLockShared(&g_adapter_lock);
            if (a3) {
                DXGI_QUERY_VIDEO_MEMORY_INFO loc;
                memset(&loc, 0, sizeof(loc));
                if (SUCCEEDED(IDXGIAdapter3_QueryVideoMemoryInfo(a3, 0u, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &loc)) &&
                    loc.Budget > 0 && loc.CurrentUsage * 100ULL >= loc.Budget * 92ULL) {
                    if (now - last_warn_ms >= 15000ULL) {
                        last_warn_ms = now;
                        log_vram_status("PRESSURE >=92%");
                    }
                }
                IDXGIAdapter3_Release(a3);
            }
        }

        /* Periodic status heartbeat */
        if (cfg.log_interval_sec > 0 &&
            now - last_log_ms >= (ULONGLONG)cfg.log_interval_sec * 1000ULL) {
            last_log_ms = now;
            if (InterlockedCompareExchange(&g_device_hooked, 0, 0) != 0) {
                log_vram_status("Status");
            }
        }
    }

    return 0;
}

static void cleanup_all(void) {
    InterlockedExchange(&g_shutting_down, 1);

    if (g_slot_CreateHeap && g_orig_CreateHeap) {
        patch_vtable_slot(g_slot_CreateHeap, (void *)g_orig_CreateHeap, NULL);
    }
    if (g_slot_CreateCommittedResource && g_orig_CreateCommittedResource) {
        patch_vtable_slot(g_slot_CreateCommittedResource, (void *)g_orig_CreateCommittedResource, NULL);
    }
    if (g_slot_CreateCommittedResource2 && g_orig_CreateCommittedResource2) {
        patch_vtable_slot(g_slot_CreateCommittedResource2, (void *)g_orig_CreateCommittedResource2, NULL);
    }
    if (g_slot_CreateCommittedResource3 && g_orig_CreateCommittedResource3) {
        patch_vtable_slot(g_slot_CreateCommittedResource3, (void *)g_orig_CreateCommittedResource3, NULL);
    }
    if (g_slot_SetResidencyPriority && g_orig_SetResidencyPriority) {
        patch_vtable_slot(g_slot_SetResidencyPriority, (void *)g_orig_SetResidencyPriority, NULL);
    }
    if (g_eat_slot && g_orig_eat_rva != 0) {
        DWORD old_prot = 0;
        if (VirtualProtect(g_eat_slot, sizeof(uint32_t), PAGE_READWRITE, &old_prot)) {
            *g_eat_slot = g_orig_eat_rva;
            VirtualProtect(g_eat_slot, sizeof(uint32_t), old_prot, &old_prot);
        }
    }

    AcquireSRWLockExclusive(&g_adapter_lock);
    if (g_adapter3) {
        if (g_budget_cookie != 0) {
            IDXGIAdapter3_UnregisterVideoMemoryBudgetChangeNotification(g_adapter3, g_budget_cookie);
            g_budget_cookie = 0;
        }
        IDXGIAdapter3_Release(g_adapter3);
        g_adapter3 = NULL;
    }
    ReleaseSRWLockExclusive(&g_adapter_lock);

    if (g_budget_event) {
        CloseHandle(g_budget_event);
        g_budget_event = NULL;
    }

    AcquireSRWLockExclusive(&g_log_lock);
    if (g_log_file != INVALID_HANDLE_VALUE) {
        CloseHandle(g_log_file);
        g_log_file = INVALID_HANDLE_VALUE;
    }
    ReleaseSRWLockExclusive(&g_log_lock);
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self_module = hinst;
        DisableThreadLibraryCalls(hinst);
        InitializeCriticalSection(&g_cfg_lock);
        g_cfg_lock_init = true;
        init_paths();
        g_worker_thread = CreateThread(NULL, 0, worker_main, NULL, 0, NULL);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (!reserved) {
            cleanup_all();
            if (g_worker_thread) {
                WaitForSingleObject(g_worker_thread, 1000);
                CloseHandle(g_worker_thread);
                g_worker_thread = NULL;
            }
            if (g_cfg_lock_init) {
                DeleteCriticalSection(&g_cfg_lock);
                g_cfg_lock_init = false;
            }
        }
    }
    return TRUE;
}
