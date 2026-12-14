/*
 * perf_opt.c - Standalone Dynamic Population, Frame-Time LOD & Collision-Ready
 *              Waypoint Teleport Mod for CNF-Larp / LarpCity (build 1.0.2.1)
 *
 * Hooks the main game loop cleanly at RVA 0x00B0BED9 (call 0x00B0BF70), avoiding
 * Menyoo DX12's callsites (0x00B0BED4 and 0x00B0C9BD) completely.
 *
 * Build:
 *   zig cc -target x86_64-windows-gnu -shared -O2 -Wall -Wextra \
 *     -o perf_opt.dll perf_opt.c -lkernel32 -luser32
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

/* --------------------------------------------------------------------------
 * Verified RVAs & Byte Signatures (Xbox Series build b99f876b74d4a77f...)
 * -------------------------------------------------------------------------- */

#define MIN_IMAGE_SIZE          0x0B000000ULL
#define NEAR_ALLOC_MAX_DIST     0x5FFF0000ULL

/* Conflict-free loop callsite (0x00B0BED9: call 0x00B0BF70) */
#define RVA_LOOP_CALLSITE       0x00B0BED9ULL
#define RVA_LOOP_ORIG_TARGET    0x00B0BF70ULL

/* Pause check prologue & pause flags */
#define RVA_PAUSE_PROLOGUE      0x00B0C990ULL
#define RVA_PAUSE_FLAG_1        0x0ABBE2E0ULL
#define RVA_PAUSE_FLAG_2        0x0ABBE2E1ULL

/* Core entity / pool pointers */
#define RVA_LOCAL_PLAYER_PED    0x0AB56E38ULL
#define RVA_CURRENT_VEHICLE     0x0AB760C8ULL
#define RVA_PED_POOL            0x0ABB6918ULL
#define RVA_VEHICLE_POOL        0x0ABBE8C8ULL

/* Entity & pool field offsets */
#define OFF_ENT_TYPE            0x30u
#define OFF_ENT_PH_INST         0x38u
#define OFF_ENT_POS             0x70u
#define OFF_ENT_ID              0x9Cu
#define ENT_TYPE_VEH            2u
#define ENT_TYPE_PED            3u
#define OFF_POOL_MAX_COUNT      0x0Cu
#define OFF_POOL_ACTIVE_COUNT   0x10u

/* Native function entry points */
#define RVA_OVERRIDE_LOD        0x03E57BB0ULL
#define RVA_WAYPOINT_MGR_READ   0x00D8A760ULL
#define RVA_HEIGHTMAP_HEIGHT    0x04E78810ULL
#define RVA_FOCUS_SET_POS       0x0275FF60ULL
#define RVA_COLLISION_REQ_AT    0x0446BD00ULL
#define RVA_GROUND_Z            0x019AFE80ULL
#define RVA_PED_TELEPORT        0x01CAAD90ULL
#define RVA_SET_ENTITY_VEL      0x0028B690ULL

/* Population density multiplier float RVAs (all 1.0f at rest) */
static const uint64_t RVA_PED_DENSITY_MULTS[6] = {
    0x06DD5894ULL, 0x06DD58A0ULL, 0x06DD58B8ULL,
    0x06DD5880ULL, 0x06DD5888ULL, 0x06DD588CULL
};
static const uint64_t RVA_VEH_DENSITY_MULTS[2] = {
    0x06DC9B8CULL, 0x06DC9B98ULL
};

/* Byte signatures verified against PE binary */
static const uint8_t SIG_LOOP_CALLSITE[5] = {
    0xE8, 0x92, 0x00, 0x00, 0x00
};
static const uint8_t SIG_PAUSE_PROLOGUE[16] = {
    0x56, 0x57, 0x48, 0x83, 0xEC, 0x28,
    0x80, 0x3D, 0x43, 0x19, 0x0B, 0x0A, 0x00,
    0x0F, 0x85, 0xA8
};
static const uint8_t SIG_OVERRIDE_LOD[16] = {
    0xC5, 0xFA, 0x11, 0x05, 0x4C, 0x66, 0x30, 0x06,
    0x80, 0x0D, 0x79, 0x66, 0x30, 0x06, 0x02, 0xC3
};
static const uint8_t SIG_WAYPOINT_MGR_READ[8] = {
    0x48, 0x8B, 0x05, 0x01, 0x1B, 0x77, 0x06, 0xC3
};
static const uint8_t SIG_HEIGHTMAP_HEIGHT[24] = {
    0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00,
    0x00, 0x00, 0xC5, 0x78, 0x29, 0x54, 0x24, 0x70,
    0xC5, 0x78, 0x29, 0x4C, 0x24, 0x60, 0xC5, 0x78
};
static const uint8_t SIG_FOCUS_SET_POS[24] = {
    0xC7, 0x05, 0xB6, 0x6F, 0x3F, 0x08, 0x02, 0x00,
    0x00, 0x00, 0xC5, 0xF8, 0x28, 0x01, 0xC5, 0xF8,
    0x29, 0x05, 0xBA, 0x6F, 0x3F, 0x08, 0xC5, 0xF8
};
static const uint8_t SIG_COLLISION_REQ_AT[16] = {
    0x48, 0x89, 0xCA, 0x48, 0x8D, 0x0D, 0xE6, 0xBB,
    0x98, 0x05, 0xE9, 0xD1, 0xFC, 0x7A, 0xFC, 0xCC
};
static const uint8_t SIG_GROUND_Z[24] = {
    0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0xC5, 0xF8,
    0x28, 0x01, 0xC4, 0xE2, 0x79, 0x18, 0x0D, 0xB9,
    0x70, 0x61, 0x04, 0xC4, 0xE2, 0x79, 0x18, 0x15
};
static const uint8_t SIG_PED_TELEPORT[20] = {
    0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54,
    0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB8,
    0x09, 0x00, 0x00, 0xC5
};
static const uint8_t SIG_SET_ENTITY_VEL[16] = {
    0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x50, 0x44,
    0x89, 0xCB, 0x4C, 0x89, 0xC6, 0x89, 0xD7, 0x48
};

/* --------------------------------------------------------------------------
 * Native ABI Types
 * -------------------------------------------------------------------------- */

#ifdef _MSC_VER
typedef __declspec(align(16)) struct AlignedVec4 {
    float v[4];
} AlignedVec4;
#else
typedef struct __attribute__((aligned(16))) AlignedVec4 {
    float v[4];
} AlignedVec4;
#endif

typedef void     (*loop_orig_fn)(void);
typedef void     (*override_lod_fn)(float scale);
typedef float    (*heightmap_height_fn)(float x, float y);
typedef void     (*focus_set_pos_fn)(const AlignedVec4* pos, const AlignedVec4* vel);
typedef void     (*collision_req_fn)(const AlignedVec4* pos);
typedef uint8_t  (*ground_z_fn)(const AlignedVec4* origin, float* out_ground, AlignedVec4* out_normal);
typedef void     (*ped_teleport_fn)(void* entity, const AlignedVec4* pos, float heading,
                                    uint32_t set_heading, uint8_t a5, uint8_t a6, uint8_t a7);
typedef void     (*set_entity_vel_fn)(void* ph_inst, uint32_t entity_id,
                                      const AlignedVec4* vel, uint32_t flag);

/* --------------------------------------------------------------------------
 * Configuration & Runtime State
 * -------------------------------------------------------------------------- */

typedef struct PerfConfig {
    int enabled;
    int waypoint_teleport_enabled;
    int auto_tp_waypoint;

    int dynamic_population;
    int per_frame_pop_clamp;
    int ped_low_count;
    int ped_soft_cap;
    float ped_base_density;
    float ped_min_density;
    int veh_low_count;
    int veh_soft_cap;
    float veh_base_density;
    float veh_min_density;

    int dynamic_lod;
    float lod_max;
    float lod_min;
    float veh_lod_max;
    float veh_lod_min;
    float target_frame_ms;

    /* v4.0 Moving-average frame-time driven smooth population ramp */
    float pop_slow_ms;
    int pop_slow_frames;
    int pop_recover_frames;
} PerfConfig;

typedef struct PendingTeleport {
    bool active;
    uintptr_t ped;
    uintptr_t entity;
    bool in_vehicle;
    AlignedVec4 target;
    ULONGLONG start_ms;
    uintptr_t focus_addr;
    uint8_t saved_focus[0x30];
} PendingTeleport;

static char g_data_dir[MAX_PATH] = {0};
static char g_ini_path[MAX_PATH] = {0};
static char g_log_path[MAX_PATH] = {0};

static SRWLOCK g_log_lock = SRWLOCK_INIT;
static HANDLE g_log_file = INVALID_HANDLE_VALUE;

static volatile LONG g_shutting_down = 0;
static volatile LONG g_tick_busy = 0;

static PerfConfig g_cfg;
static CRITICAL_SECTION g_cfg_lock;
static bool g_cfg_lock_init = false;

static uintptr_t g_base = 0;
static void* g_trampoline_page = NULL;
static uint8_t* g_callsite_rel32_addr = NULL;
static int32_t g_orig_callsite_rel32 = 0;
static int g_hook_installed = 0;

static loop_orig_fn g_orig_loop_fn = NULL;
static override_lod_fn g_override_lod = NULL;
static heightmap_height_fn g_heightmap_height = NULL;
static focus_set_pos_fn g_focus_set_pos = NULL;
static collision_req_fn g_collision_req = NULL;
static ground_z_fn g_ground_z = NULL;
static ped_teleport_fn g_ped_teleport = NULL;
static set_entity_vel_fn g_set_entity_vel = NULL;

static bool g_static_ptrs_ok = false;
static bool g_sig_pause_ok = false;
static bool g_sig_lod_ok = false;
static bool g_sig_wp_mgr_ok = false;
static bool g_sig_wp_tp_ok = false;
static bool g_pools_ok = false;

static uintptr_t g_cached_ped_pool = 0;
static uintptr_t g_cached_veh_pool = 0;
static uintptr_t g_wp_mgr_global = 0;
static uintptr_t g_focus_struct_addr = 0;
static bool g_ped_mult_ok[6] = {false};
static bool g_veh_mult_ok[2] = {false};

/* Runtime tick state (owned exclusively by main game loop thread) */
static PendingTeleport g_pending = {0};
static bool g_want_tp = false;
static bool g_prev_f6_down = false;
static bool g_auto_latched = false;
static float g_auto_last_x = 0.0f;
static float g_auto_last_y = 0.0f;

static ULONGLONG g_last_pop_ms = 0;
static ULONGLONG g_last_veh_check_ms = 0;
static ULONGLONG g_last_status_ms = 0;
static uint32_t g_last_peds = 0;
static uint32_t g_last_peds_max = 0;
static uint32_t g_last_vehs = 0;
static uint32_t g_last_vehs_max = 0;
static float g_last_ped_mult = 1.0f;
static float g_last_veh_mult = 1.0f;
static float g_target_ped_mult = 0.10f;
static float g_target_veh_mult = 0.10f;
static float g_cur_ped_mult = 0.10f;
static float g_cur_veh_mult = 0.10f;
static bool g_in_vehicle_cached = false;

static LARGE_INTEGER g_qpc_freq = {0};
static LARGE_INTEGER g_last_qpc = {0};
static double g_ema_ms = 32.0;
static double g_ema_fast_ms = 32.0;

/* v4.0 16-frame ring buffer moving average & consecutive streak state */
#define FT_RING_LEN 16
static double g_ft_ring[FT_RING_LEN] = {0};
static int g_ft_ring_idx = 0;
static int g_ft_ring_count = 0;
static double g_ft_ring_sum = 0.0;
static double g_ma_ms = 32.0;
static int g_slow_streak = 0;
static int g_fast_streak = 0;
static float g_pop_pressure_scale = 1.0f;

static float g_cur_lod = 0.65f;
static float g_eff_lod_min = 0.45f;
static float g_eff_lod_max = 0.85f;

/* --------------------------------------------------------------------------
 * Logging Helper
 * -------------------------------------------------------------------------- */

static void mod_logf(const char* fmt, ...) {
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

/* --------------------------------------------------------------------------
 * Safe Memory Helpers
 * -------------------------------------------------------------------------- */

static inline bool is_valid_user_ptr(uintptr_t p) {
    return p >= 0x10000ULL && p < 0x00007FFFFFFFFFFFULL && (p & 7ULL) == 0;
}

static bool is_readable_range(const void* addr, size_t size) {
    if (!addr || size == 0) return false;
    uintptr_t cur = (uintptr_t)addr;
    uintptr_t end = cur + size;
    if (end < cur) return false;
    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)cur, &mbi, sizeof(mbi)) == 0) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        DWORD acc = mbi.Protect & 0xFFu;
        if (acc != PAGE_READONLY && acc != PAGE_READWRITE &&
            acc != PAGE_EXECUTE_READ && acc != PAGE_EXECUTE_READWRITE &&
            acc != PAGE_WRITECOPY && acc != PAGE_EXECUTE_WRITECOPY) {
            return false;
        }
        uintptr_t region_end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (region_end <= cur) return false;
        cur = region_end;
    }
    return true;
}

static bool is_writable_range(const void* addr, size_t size) {
    if (!addr || size == 0) return false;
    uintptr_t cur = (uintptr_t)addr;
    uintptr_t end = cur + size;
    if (end < cur) return false;
    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)cur, &mbi, sizeof(mbi)) == 0) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        DWORD acc = mbi.Protect & 0xFFu;
        if (acc != PAGE_READWRITE && acc != PAGE_EXECUTE_READWRITE &&
            acc != PAGE_WRITECOPY && acc != PAGE_EXECUTE_WRITECOPY) {
            return false;
        }
        uintptr_t region_end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (region_end <= cur) return false;
        cur = region_end;
    }
    return true;
}

static bool safe_read_bytes(uintptr_t addr, void* dst, size_t size) {
    if (!is_readable_range((const void*)addr, size)) return false;
    memcpy(dst, (const void*)addr, size);
    return true;
}

static bool safe_write_bytes(uintptr_t addr, const void* src, size_t size) {
    if (!is_writable_range((const void*)addr, size)) return false;
    memcpy((void*)addr, src, size);
    return true;
}

static bool safe_read_u64(uintptr_t addr, uint64_t* out) {
    return safe_read_bytes(addr, out, sizeof(uint64_t));
}

static bool safe_read_u32(uintptr_t addr, uint32_t* out) {
    return safe_read_bytes(addr, out, sizeof(uint32_t));
}

static bool safe_read_u8(uintptr_t addr, uint8_t* out) {
    return safe_read_bytes(addr, out, sizeof(uint8_t));
}

static bool try_read_process_mem(uintptr_t addr, void* dst, size_t size) {
    if (!addr || !dst || size == 0) return false;
    SIZE_T nread = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)addr, dst, size, &nread) != 0 &&
           nread == size;
}

static bool check_sig(uintptr_t base, uint64_t rva, const uint8_t* sig, size_t len) {
    if (len == 0 || len > 64u) return false;
    uint8_t buf[64];
    if (!try_read_process_mem(base + rva, buf, len)) return false;
    return memcmp(buf, sig, len) == 0;
}

/* --------------------------------------------------------------------------
 * Configuration Loading (INI)
 * -------------------------------------------------------------------------- */

static void set_default_config(PerfConfig* c) {
    memset(c, 0, sizeof(*c));
    c->enabled = 1;
    c->waypoint_teleport_enabled = 1;
    c->auto_tp_waypoint = 0;

    c->dynamic_population = 1;
    c->per_frame_pop_clamp = 1;
    c->ped_low_count = 20;
    c->ped_soft_cap = 45;
    c->ped_base_density = 0.10f;
    c->ped_min_density = 0.05f;
    c->veh_low_count = 40;
    c->veh_soft_cap = 90;
    c->veh_base_density = 0.10f;
    c->veh_min_density = 0.05f;

    c->dynamic_lod = 1;
    c->lod_max = 1.00f;
    c->lod_min = 0.85f;
    c->veh_lod_max = 1.00f;
    c->veh_lod_min = 0.80f;
    c->target_frame_ms = 34.0f;

    c->pop_slow_ms = 33.3f;
    c->pop_slow_frames = 15;
    c->pop_recover_frames = 45;
}

static char* trim_ws(char* s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
    size_t len = strlen(s);
    while (len > 0) {
        char ch = s[len - 1];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            s[--len] = '\0';
        } else {
            break;
        }
    }
    return s;
}

static float clampf_val(float v, float lo, float hi) {
    if (!isfinite(v)) return lo;
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int clampi_val(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void load_ini(void) {
    PerfConfig c;
    set_default_config(&c);

    HANDLE f = CreateFileA(
        g_ini_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER li;
        if (GetFileSizeEx(f, &li) && li.QuadPart > 0 && li.QuadPart <= (1024LL * 1024LL)) {
            size_t sz = (size_t)li.QuadPart;
            char* buf = (char*)HeapAlloc(GetProcessHeap(), 0, sz + 1u);
            if (buf) {
                DWORD got = 0;
                if (ReadFile(f, buf, (DWORD)sz, &got, NULL)) {
                    buf[got] = '\0';
                    char* cur = buf;
                    if (got >= 3 && (uint8_t)cur[0] == 0xEF &&
                        (uint8_t)cur[1] == 0xBB && (uint8_t)cur[2] == 0xBF) {
                        cur += 3;
                    }
                    while (*cur) {
                        char* nl = strchr(cur, '\n');
                        if (nl) *nl = '\0';
                        char* line = trim_ws(cur);
                        if (line[0] && line[0] != '#' && line[0] != ';' && line[0] != '[') {
                            char* eq = strchr(line, '=');
                            if (eq) {
                                *eq = '\0';
                                char* k = trim_ws(line);
                                char* v = trim_ws(eq + 1);
                                if (_stricmp(k, "enabled") == 0) c.enabled = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "waypoint_teleport_enabled") == 0) c.waypoint_teleport_enabled = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "auto_tp_waypoint") == 0) c.auto_tp_waypoint = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "dynamic_population") == 0) c.dynamic_population = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "per_frame_pop_clamp") == 0) c.per_frame_pop_clamp = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "ped_low_count") == 0) c.ped_low_count = atoi(v);
                                else if (_stricmp(k, "ped_soft_cap") == 0) c.ped_soft_cap = atoi(v);
                                else if (_stricmp(k, "ped_base_density") == 0) c.ped_base_density = (float)atof(v);
                                else if (_stricmp(k, "ped_min_density") == 0) c.ped_min_density = (float)atof(v);
                                else if (_stricmp(k, "veh_low_count") == 0) c.veh_low_count = atoi(v);
                                else if (_stricmp(k, "veh_soft_cap") == 0) c.veh_soft_cap = atoi(v);
                                else if (_stricmp(k, "veh_base_density") == 0) c.veh_base_density = (float)atof(v);
                                else if (_stricmp(k, "veh_min_density") == 0) c.veh_min_density = (float)atof(v);
                                else if (_stricmp(k, "mission_ped_density") == 0) { (void)v; }
                                else if (_stricmp(k, "mission_veh_density") == 0) { (void)v; }
                                else if (_stricmp(k, "dynamic_lod") == 0) c.dynamic_lod = atoi(v) ? 1 : 0;
                                else if (_stricmp(k, "lod_max") == 0) c.lod_max = (float)atof(v);
                                else if (_stricmp(k, "lod_min") == 0) c.lod_min = (float)atof(v);
                                else if (_stricmp(k, "veh_lod_max") == 0) c.veh_lod_max = (float)atof(v);
                                else if (_stricmp(k, "veh_lod_min") == 0) c.veh_lod_min = (float)atof(v);
                                else if (_stricmp(k, "lod_mission_min") == 0) { (void)v; }
                                else if (_stricmp(k, "target_frame_ms") == 0) c.target_frame_ms = (float)atof(v);
                                else if (_stricmp(k, "pop_slow_ms") == 0) c.pop_slow_ms = (float)atof(v);
                                else if (_stricmp(k, "pop_slow_frames") == 0) c.pop_slow_frames = atoi(v);
                                else if (_stricmp(k, "pop_recover_frames") == 0) c.pop_recover_frames = atoi(v);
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

    c.ped_low_count = clampi_val(c.ped_low_count, 2, 550);
    c.ped_soft_cap = clampi_val(c.ped_soft_cap, c.ped_low_count + 1, 680);
    c.ped_base_density = clampf_val(c.ped_base_density, 0.05f, 2.0f);
    c.ped_min_density = clampf_val(c.ped_min_density, 0.05f, c.ped_base_density);

    c.veh_low_count = clampi_val(c.veh_low_count, 2, 550);
    c.veh_soft_cap = clampi_val(c.veh_soft_cap, c.veh_low_count + 1, 680);
    c.veh_base_density = clampf_val(c.veh_base_density, 0.05f, 2.0f);
    c.veh_min_density = clampf_val(c.veh_min_density, 0.05f, c.veh_base_density);

    c.lod_min = clampf_val(c.lod_min, 0.25f, 1.5f);
    c.lod_max = clampf_val(c.lod_max, c.lod_min, 2.0f);
    c.veh_lod_min = clampf_val(c.veh_lod_min, 0.25f, 1.5f);
    c.veh_lod_max = clampf_val(c.veh_lod_max, c.veh_lod_min, 2.0f);
    c.target_frame_ms = clampf_val(c.target_frame_ms, 10.0f, 100.0f);
    c.pop_slow_ms = clampf_val(c.pop_slow_ms, 12.0f, 100.0f);
    c.pop_slow_frames = clampi_val(c.pop_slow_frames, 3, 180);
    c.pop_recover_frames = clampi_val(c.pop_recover_frames, 10, 360);

    if (g_cfg_lock_init) EnterCriticalSection(&g_cfg_lock);
    g_cfg = c;
    if (g_cfg_lock_init) LeaveCriticalSection(&g_cfg_lock);
}

/* --------------------------------------------------------------------------
 * PE Image Discovery & Hook Setup
 * -------------------------------------------------------------------------- */

static bool match_game_module(uintptr_t base) {
    IMAGE_DOS_HEADER dos;
    if (!try_read_process_mem(base, &dos, sizeof(dos))) return false;
    if (dos.e_magic != IMAGE_DOS_SIGNATURE) return false;
    if (dos.e_lfanew <= 0 || dos.e_lfanew > 0x1000) return false;

    IMAGE_NT_HEADERS64 nt;
    if (!try_read_process_mem(base + (uintptr_t)dos.e_lfanew, &nt, sizeof(nt))) return false;
    if (nt.Signature != IMAGE_NT_SIGNATURE) return false;
    if (nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;
    if (nt.OptionalHeader.SizeOfImage < MIN_IMAGE_SIZE) return false;

    return check_sig(base, RVA_PAUSE_PROLOGUE, SIG_PAUSE_PROLOGUE, sizeof(SIG_PAUSE_PROLOGUE)) &&
           check_sig(base, RVA_LOOP_CALLSITE, SIG_LOOP_CALLSITE, sizeof(SIG_LOOP_CALLSITE));
}

typedef BOOL (WINAPI *pfn_K32EnumProcessModules)(
    HANDLE hProcess, HMODULE* lphModule, DWORD cb, LPDWORD lpcbNeeded);

static uintptr_t find_game_image_base(void) {
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    pfn_K32EnumProcessModules enum_mods = NULL;
    if (k32) {
        enum_mods = (pfn_K32EnumProcessModules)(void*)GetProcAddress(
            k32, "K32EnumProcessModules");
    }

    if (enum_mods) {
        HMODULE mods[1024];
        DWORD needed = 0;
        if (enum_mods(GetCurrentProcess(), mods, sizeof(mods), &needed)) {
            DWORD count = needed / sizeof(HMODULE);
            if (count > 1024u) count = 1024u;
            for (DWORD i = 0; i < count; ++i) {
                uintptr_t base = (uintptr_t)mods[i];
                if (match_game_module(base)) return base;
            }
        }
    }

    uintptr_t addr = 0;
    uintptr_t last_alloc = 0;
    while (addr < 0x7FFFFFFFFFFFULL) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi)) == 0) break;
        uintptr_t base = (uintptr_t)mbi.AllocationBase;
        if (mbi.State == MEM_COMMIT &&
            !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
            base != 0 && base != last_alloc) {
            last_alloc = base;
            if (match_game_module(base)) return base;
        }
        uintptr_t next = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (next <= addr) break;
        addr = next;
    }
    return 0;
}

static void* alloc_near(uintptr_t target, size_t size) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t gran = si.dwAllocationGranularity ? si.dwAllocationGranularity : 0x10000ULL;
    uintptr_t min_addr = (target > NEAR_ALLOC_MAX_DIST) ? (target - NEAR_ALLOC_MAX_DIST) : 0x10000ULL;
    uintptr_t max_addr = target + NEAR_ALLOC_MAX_DIST;
    if (max_addr < target) max_addr = 0x7FFFFFFF0000ULL;

    uintptr_t addr = min_addr;
    while (addr < max_addr) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi)) == 0) break;
        if (mbi.State == MEM_FREE) {
            uintptr_t r_start = (uintptr_t)mbi.BaseAddress;
            uintptr_t r_end = r_start + mbi.RegionSize;
            uintptr_t cand = (r_start + gran - 1u) & ~(gran - 1u);
            if (cand < min_addr) cand = (min_addr + gran - 1u) & ~(gran - 1u);
            if (cand + size <= r_end && cand <= max_addr) {
                void* p = VirtualAlloc(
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

static void emit_abs_jmp(uint8_t* dst, const void* target) {
    uint64_t val = (uint64_t)(uintptr_t)target;
    dst[0] = 0xFF;
    dst[1] = 0x25;
    dst[2] = 0x00;
    dst[3] = 0x00;
    dst[4] = 0x00;
    dst[5] = 0x00;
    memcpy(dst + 6, &val, 8);
}

/* --------------------------------------------------------------------------
 * Game State Readers
 * -------------------------------------------------------------------------- */

static bool is_game_paused_fast(void) {
    if (!g_sig_pause_ok) return false;
    if (*(const volatile uint8_t*)(g_base + RVA_PAUSE_FLAG_1) != 0) return true;
    if (*(const volatile uint8_t*)(g_base + RVA_PAUSE_FLAG_2) != 0) return true;
    return false;
}

static uintptr_t read_local_ped_fast(void) {
    if (!g_static_ptrs_ok) return 0;
    uint64_t p = *(const volatile uint64_t*)(g_base + RVA_LOCAL_PLAYER_PED);
    return is_valid_user_ptr((uintptr_t)p) ? (uintptr_t)p : 0;
}

static uintptr_t read_local_ped(void) {
    uint64_t p = 0;
    if (!safe_read_u64(g_base + RVA_LOCAL_PLAYER_PED, &p) || p == 0) return 0;
    uint8_t etype = 0;
    if (!safe_read_u8((uintptr_t)p + OFF_ENT_TYPE, &etype) || etype != ENT_TYPE_PED) return 0;
    return (uintptr_t)p;
}

static bool valid_xy(float x, float y) {
    return isfinite(x) && isfinite(y) && fabsf(x) <= 100000.0f && fabsf(y) <= 100000.0f;
}

static uintptr_t read_current_vehicle(uintptr_t ped) {
    uint64_t v = 0;
    if (!safe_read_u64(g_base + RVA_CURRENT_VEHICLE, &v) || v == 0) return 0;
    uint8_t etype = 0;
    if (!safe_read_u8((uintptr_t)v + OFF_ENT_TYPE, &etype) || etype != ENT_TYPE_VEH) return 0;
    if (ped != 0) {
        AlignedVec4 ppos = {{0}}, vpos = {{0}};
        if (safe_read_bytes(ped + OFF_ENT_POS, &ppos, sizeof(ppos)) &&
            safe_read_bytes((uintptr_t)v + OFF_ENT_POS, &vpos, sizeof(vpos)) &&
            valid_xy(ppos.v[0], ppos.v[1]) && valid_xy(vpos.v[0], vpos.v[1])) {
            float dx = ppos.v[0] - vpos.v[0];
            float dy = ppos.v[1] - vpos.v[1];
            float dz = ppos.v[2] - vpos.v[2];
            if ((dx * dx + dy * dy + dz * dz) > 144.0f) return 0;
        }
    }
    return (uintptr_t)v;
}

static bool read_pool_counts_cached(uint64_t pool_ptr_rva, uintptr_t* cache_slot,
                                    uint32_t* out_active, uint32_t* out_max) {
    if (!g_static_ptrs_ok) return false;
    uint64_t pool = *(const volatile uint64_t*)(g_base + pool_ptr_rva);
    if (!is_valid_user_ptr((uintptr_t)pool)) return false;

    if ((uintptr_t)pool != *cache_slot) {
        if (!is_readable_range((const void*)(uintptr_t)pool, 0x18u)) return false;
        *cache_slot = (uintptr_t)pool;
    }

    uint32_t max_c = *(const volatile uint32_t*)((uintptr_t)pool + OFF_POOL_MAX_COUNT);
    uint32_t act_c = *(const volatile uint32_t*)((uintptr_t)pool + OFF_POOL_ACTIVE_COUNT);
    if (max_c == 0 || max_c >= 65536u || act_c > max_c) return false;
    *out_active = act_c;
    *out_max = max_c;
    return true;
}

static bool read_player_waypoint(float* out_x, float* out_y) {
    if (!g_sig_wp_mgr_ok || g_wp_mgr_global == 0) return false;
    uint64_t mgr = 0;
    if (!safe_read_u64(g_wp_mgr_global, &mgr) || mgr == 0) return false;
    uint8_t rec[0x30];
    if (!safe_read_bytes((uintptr_t)mgr, rec, sizeof(rec))) return false;
    uint64_t blip = 0;
    memcpy(&blip, rec + 0x08, sizeof(blip));
    if (blip == 0 && rec[0x2E] == 0) return false;
    float x = 0.0f, y = 0.0f;
    memcpy(&x, rec + 0x14, sizeof(x));
    memcpy(&y, rec + 0x18, sizeof(y));
    if (!valid_xy(x, y)) return false;
    *out_x = x;
    *out_y = y;
    return true;
}

/* --------------------------------------------------------------------------
 * Collision-Ready Waypoint Teleport (PR #11 Verified Sequence)
 * -------------------------------------------------------------------------- */

static bool owns_focus(const uint8_t focus[0x30], const AlignedVec4* target) {
    uint32_t mode = 0;
    memcpy(&mode, focus, sizeof(mode));
    if (mode != 2u) return false;
    return memcmp(focus + 0x10, target->v, sizeof(float) * 3u) == 0;
}

static void cancel_pending_teleport(const char* reason) {
    if (!g_pending.active) return;
    if (g_pending.focus_addr != 0) {
        uint8_t cur[0x30];
        if (safe_read_bytes(g_pending.focus_addr, cur, sizeof(cur)) &&
            owns_focus(cur, &g_pending.target)) {
            safe_write_bytes(g_pending.focus_addr, g_pending.saved_focus, sizeof(g_pending.saved_focus));
        }
    }
    if (reason) {
        mod_logf("Waypoint TP %s (target=%.1f, %.1f)", reason,
                 g_pending.target.v[0], g_pending.target.v[1]);
    }
    memset(&g_pending, 0, sizeof(g_pending));
}

static bool begin_waypoint_teleport(uintptr_t ped, uintptr_t entity, bool in_veh, float wp_x, float wp_y) {
    if (!g_sig_wp_tp_ok || ped == 0 || entity == 0 || g_focus_struct_addr == 0) return false;
    if (!valid_xy(wp_x, wp_y)) return false;

    cancel_pending_teleport("superseded");

    uint8_t saved[0x30];
    if (!is_writable_range((const void*)g_focus_struct_addr, sizeof(saved))) return false;
    if (!safe_read_bytes(g_focus_struct_addr, saved, sizeof(saved))) return false;

    float z = g_heightmap_height(wp_x, wp_y);
    if (!isfinite(z) || z < -1000.0f || z > 10000.0f) {
        mod_logf("Waypoint TP aborted: heightmap returned invalid z=%.2f at (%.1f, %.1f)", z, wp_x, wp_y);
        return false;
    }

    AlignedVec4 target = {{ wp_x, wp_y, z + 1.0f, 0.0f }};
    AlignedVec4 zero_vel = {{ 0.0f, 0.0f, 0.0f, 0.0f }};

    g_pending.active = true;
    g_pending.ped = ped;
    g_pending.entity = entity;
    g_pending.in_vehicle = in_veh;
    g_pending.target = target;
    g_pending.start_ms = GetTickCount64();
    g_pending.focus_addr = g_focus_struct_addr;
    memcpy(g_pending.saved_focus, saved, sizeof(saved));

    g_focus_set_pos(&g_pending.target, &zero_vel);

    mod_logf("Waypoint TP started: target=(%.1f, %.1f, hm=%.1f) in_veh=%d",
             wp_x, wp_y, z, in_veh ? 1 : 0);
    return true;
}

static void step_pending_waypoint(uintptr_t ped, uintptr_t entity) {
    (void)entity;
    if (!g_pending.active) return;

    if (ped == 0 || ped != g_pending.ped) {
        cancel_pending_teleport("cancelled (player changed)");
        return;
    }

    /* Always teleport CPed* with RVA_PED_TELEPORT (passing CVehicle* crashes or cancels in_veh) */
    uintptr_t tp_entity = ped;
    ULONGLONG elapsed = GetTickCount64() - g_pending.start_ms;
    if (elapsed >= 15000ULL) {
        cancel_pending_teleport("timed out after 15s");
        return;
    }

    float wp_x = 0.0f, wp_y = 0.0f;
    if (!read_player_waypoint(&wp_x, &wp_y)) {
        cancel_pending_teleport("cancelled (pin removed)");
        return;
    }
    float dx = wp_x - g_pending.target.v[0];
    float dy = wp_y - g_pending.target.v[1];
    if (sqrtf(dx * dx + dy * dy) >= 3.0f) {
        cancel_pending_teleport("cancelled (pin moved)");
        return;
    }

    uint8_t focus_cur[0x30];
    if (!safe_read_bytes(g_pending.focus_addr, focus_cur, sizeof(focus_cur)) ||
        !owns_focus(focus_cur, &g_pending.target)) {
        /* Another game system claimed streaming focus; do not overwrite it */
        g_pending.focus_addr = 0;
        cancel_pending_teleport("cancelled (focus replaced by game)");
        return;
    }

    g_collision_req(&g_pending.target);

    AlignedVec4 origin = {{
        g_pending.target.v[0],
        g_pending.target.v[1],
        g_pending.target.v[2] + 100.0f,
        0.0f
    }};
    AlignedVec4 normal = {{ 0.0f, 0.0f, 0.0f, 0.0f }};
    float ground = 0.0f;
    uint8_t hit = g_ground_z(&origin, &ground, &normal);

    if (hit != 0 && isfinite(ground) && ground >= -1000.0f && ground <= 10000.0f) {
        float z_off = 1.00f;
        AlignedVec4 landing = {{ g_pending.target.v[0], g_pending.target.v[1], ground + z_off, 0.0f }};
        g_ped_teleport((void*)tp_entity, &landing, 0.0f, 0u, 1u, 1u, 1u);

        uint64_t ph_inst = 0;
        uint32_t ent_id = 0;
        if (safe_read_u64(tp_entity + OFF_ENT_PH_INST, &ph_inst) && ph_inst != 0 &&
            safe_read_u32(tp_entity + OFF_ENT_ID, &ent_id) && ent_id != 0) {
            AlignedVec4 zero_vel = {{ 0.0f, 0.0f, 0.0f, 0.0f }};
            g_set_entity_vel((void*)(uintptr_t)ph_inst, ent_id, &zero_vel, 1u);
        }

        mod_logf("Waypoint TP landed cleanly at (%.1f, %.1f, %.2f) in %llu ms (in_veh=%d)",
                 landing.v[0], landing.v[1], landing.v[2],
                 (unsigned long long)elapsed, g_pending.in_vehicle ? 1 : 0);
        cancel_pending_teleport(NULL);
    }
}

/* --------------------------------------------------------------------------
 * Dynamic Population & Frame-Time LOD Control
 * -------------------------------------------------------------------------- */

static void write_density_mults(float ped_mult, float veh_mult) {
    for (int i = 0; i < 6; ++i) {
        if (g_ped_mult_ok[i]) {
            *(volatile float*)(g_base + RVA_PED_DENSITY_MULTS[i]) = ped_mult;
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (g_veh_mult_ok[i]) {
            *(volatile float*)(g_base + RVA_VEH_DENSITY_MULTS[i]) = veh_mult;
        }
    }
    g_last_ped_mult = ped_mult;
    g_last_veh_mult = veh_mult;
}

static float compute_soft_cap_mult(uint32_t count, int low_c, int cap_c, float base_d, float min_d) {
    if ((int)count <= low_c) return base_d;
    if ((int)count >= cap_c) return min_d;
    float t = (float)((int)count - low_c) / (float)(cap_c - low_c);
    return base_d + t * (min_d - base_d);
}

static float slew_toward(float cur, float target, float max_step) {
    if (cur < target) {
        cur += max_step;
        return (cur > target) ? target : cur;
    }
    if (cur > target) {
        cur -= max_step;
        return (cur < target) ? target : cur;
    }
    return cur;
}

static void update_frame_timing(const PerfConfig* cfg) {
    LARGE_INTEGER now_qpc;
    QueryPerformanceCounter(&now_qpc);
    if (g_last_qpc.QuadPart != 0 && g_qpc_freq.QuadPart > 0) {
        double dt_ms = (double)(now_qpc.QuadPart - g_last_qpc.QuadPart) * 1000.0 /
                       (double)g_qpc_freq.QuadPart;
        /* Ignore pause/loading hitches (>120ms) and bogus micro-ticks (<4ms) */
        if (dt_ms >= 4.0 && dt_ms <= 120.0) {
            g_ema_fast_ms = g_ema_fast_ms * 0.82 + dt_ms * 0.18;
            g_ema_ms = g_ema_ms * 0.94 + dt_ms * 0.06;

            /* Exact 16-frame ring-buffer moving average */
            if (g_ft_ring_count < FT_RING_LEN) {
                g_ft_ring[g_ft_ring_idx] = dt_ms;
                g_ft_ring_sum += dt_ms;
                g_ft_ring_count++;
            } else {
                g_ft_ring_sum -= g_ft_ring[g_ft_ring_idx];
                g_ft_ring[g_ft_ring_idx] = dt_ms;
                g_ft_ring_sum += dt_ms;
            }
            g_ft_ring_idx = (g_ft_ring_idx + 1) % FT_RING_LEN;
            g_ma_ms = g_ft_ring_sum / (double)g_ft_ring_count;

            /* Consecutive moving-average streak -> smooth gradual population pressure ramp */
            double slow_thresh = (double)cfg->pop_slow_ms;
            double fast_thresh = slow_thresh - 2.8;
            if (g_ma_ms >= slow_thresh) {
                g_slow_streak++;
                g_fast_streak = 0;
                if (g_slow_streak >= cfg->pop_slow_frames) {
                    /* Gradual step-down (proportional to overshoot, never a sudden cliff) */
                    double over = (g_ma_ms - slow_thresh) / 10.0;
                    if (over < 0.0) over = 0.0;
                    if (over > 1.5) over = 1.5;
                    g_pop_pressure_scale -= (float)(0.012 + 0.015 * over);
                    if (g_pop_pressure_scale < 0.0f) g_pop_pressure_scale = 0.0f;
                }
            } else if (g_ma_ms <= fast_thresh) {
                g_fast_streak++;
                g_slow_streak = 0;
                if (g_fast_streak >= cfg->pop_recover_frames) {
                    g_pop_pressure_scale += 0.004f;
                    if (g_pop_pressure_scale > 1.0f) g_pop_pressure_scale = 1.0f;
                }
            } else {
                /* Inside hysteresis deadband: gently bleed streak counters without oscillating */
                if (g_slow_streak > 0) g_slow_streak--;
                if (g_fast_streak > 0) g_fast_streak--;
            }
        }
    }
    g_last_qpc = now_qpc;
}

static void step_population(const PerfConfig* cfg, ULONGLONG now_ms) {
    if (!cfg->enabled || !cfg->dynamic_population || !g_pools_ok) return;

    if (now_ms - g_last_pop_ms >= 250ULL) {
        g_last_pop_ms = now_ms;

        uint32_t peds = 0, pmax = 0, vehs = 0, vmax = 0;
        bool got_p = read_pool_counts_cached(RVA_PED_POOL, &g_cached_ped_pool, &peds, &pmax);
        bool got_v = read_pool_counts_cached(RVA_VEHICLE_POOL, &g_cached_veh_pool, &vehs, &vmax);
        if (got_p) { g_last_peds = peds; g_last_peds_max = pmax; }
        if (got_v) { g_last_vehs = vehs; g_last_vehs_max = vmax; }

        float p_mult = cfg->ped_base_density;
        float v_mult = cfg->veh_base_density;

        if (got_p) {
            p_mult = compute_soft_cap_mult(peds, cfg->ped_low_count, cfg->ped_soft_cap,
                                           cfg->ped_base_density, cfg->ped_min_density);
        }
        if (got_v) {
            v_mult = compute_soft_cap_mult(vehs, cfg->veh_low_count, cfg->veh_soft_cap,
                                           cfg->veh_base_density, cfg->veh_min_density);
        }

        /* Blend smoothly toward safe floor based on consecutive moving-average frame-time pressure */
        p_mult = cfg->ped_min_density + (p_mult - cfg->ped_min_density) * g_pop_pressure_scale;
        v_mult = cfg->veh_min_density + (v_mult - cfg->veh_min_density) * g_pop_pressure_scale;

        g_target_ped_mult = p_mult;
        g_target_veh_mult = v_mult;
        g_cur_ped_mult = slew_toward(g_cur_ped_mult, g_target_ped_mult, 0.012f);
        g_cur_veh_mult = slew_toward(g_cur_veh_mult, g_target_veh_mult, 0.012f);
        write_density_mults(g_cur_ped_mult, g_cur_veh_mult);
    } else if (cfg->per_frame_pop_clamp) {
        /* Smoothly slew and re-assert density multipliers every frame so zone scripts cannot override them */
        g_cur_ped_mult = slew_toward(g_cur_ped_mult, g_target_ped_mult, 0.004f);
        g_cur_veh_mult = slew_toward(g_cur_veh_mult, g_target_veh_mult, 0.004f);
        write_density_mults(g_cur_ped_mult, g_cur_veh_mult);
    }
}

static void step_dynamic_lod(const PerfConfig* cfg, uintptr_t ped, ULONGLONG now_ms) {
    if (!cfg->enabled || !cfg->dynamic_lod || !g_sig_lod_ok) return;

    /* Lightweight cached vehicle state check (4 Hz) for context-aware driving vs on-foot LOD bounds */
    if (now_ms - g_last_veh_check_ms >= 250ULL) {
        g_last_veh_check_ms = now_ms;
        g_in_vehicle_cached = (read_current_vehicle(ped) != 0);
    }

    /* Smoothly slew effective LOD bounds between on-foot and driving profiles */
    float want_min = g_in_vehicle_cached ? cfg->veh_lod_min : cfg->lod_min;
    float want_max = g_in_vehicle_cached ? cfg->veh_lod_max : cfg->lod_max;
    g_eff_lod_min = slew_toward(g_eff_lod_min, want_min, 0.005f);
    g_eff_lod_max = slew_toward(g_eff_lod_max, want_max, 0.005f);
    if (g_eff_lod_max < g_eff_lod_min) g_eff_lod_max = g_eff_lod_min;

    /* Dual-rate hysteresis controller: drop fast to protect 30 FPS, recover slowly to prevent pop-in flicker */
    double target = (double)cfg->target_frame_ms;
    if (g_ema_fast_ms >= target + 1.2) {
        double over = (g_ema_fast_ms - target) / 10.0;
        if (over > 1.5) over = 1.5;
        if (over < 0.0) over = 0.0;
        g_cur_lod -= (float)(0.008 + 0.016 * over);
    } else if (g_ema_fast_ms <= target - 2.0 && g_ema_ms <= target - 1.5) {
        g_cur_lod += 0.0025f;
    }

    g_cur_lod = clampf_val(g_cur_lod, g_eff_lod_min, g_eff_lod_max);
    g_override_lod(g_cur_lod);
}

/* --------------------------------------------------------------------------
 * Hotkey Processing (Foreground Window Scoped)
 * -------------------------------------------------------------------------- */

static bool is_our_window_foreground(void) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static void process_hotkeys(void) {
    bool f6_down = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
    if (f6_down && !g_prev_f6_down && is_our_window_foreground()) {
        bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        bool alt   = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
        bool ctrl  = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;

        if (ctrl && !alt && !shift) {
            load_ini();
            g_last_pop_ms = 0;
            mod_logf("Hotkey Ctrl+F6: reloaded perf_opt.ini (enabled=%d auto_tp=%d dyn_pop=%d dyn_lod=%d)",
                     g_cfg.enabled, g_cfg.auto_tp_waypoint, g_cfg.dynamic_population, g_cfg.dynamic_lod);
        } else if (alt && !ctrl && !shift) {
            EnterCriticalSection(&g_cfg_lock);
            g_cfg.enabled = g_cfg.enabled ? 0 : 1;
            int en = g_cfg.enabled;
            float pb = g_cfg.ped_base_density;
            float vb = g_cfg.veh_base_density;
            LeaveCriticalSection(&g_cfg_lock);
            if (!en) {
                write_density_mults(pb, vb);
                if (g_sig_lod_ok) g_override_lod(1.0f);
            }
            mod_logf("Hotkey Alt+F6: dynamic population & LOD optimizer %s", en ? "ON" : "OFF");
        } else if (shift && !ctrl && !alt) {
            EnterCriticalSection(&g_cfg_lock);
            g_cfg.auto_tp_waypoint = g_cfg.auto_tp_waypoint ? 0 : 1;
            int atp = g_cfg.auto_tp_waypoint;
            LeaveCriticalSection(&g_cfg_lock);
            g_auto_latched = false;
            mod_logf("Hotkey Shift+F6: auto_tp_waypoint %s", atp ? "ON" : "OFF");
        } else if (!ctrl && !alt && !shift) {
            if (g_cfg.waypoint_teleport_enabled && g_sig_wp_tp_ok) {
                if (g_pending.active) {
                    cancel_pending_teleport("cancelled by user (F6)");
                    g_want_tp = false;
                } else {
                    g_want_tp = true;
                }
            } else {
                mod_logf("Hotkey F6 ignored (enabled=%d wp_sig=%d)",
                         g_cfg.waypoint_teleport_enabled, g_sig_wp_tp_ok ? 1 : 0);
            }
        }
    }
    g_prev_f6_down = f6_down;
}

/* --------------------------------------------------------------------------
 * Main Loop Detour (Runs Once Per Frame After 0x00B0BF70)
 * -------------------------------------------------------------------------- */

static void perf_opt_on_tick(void) {
    if (InterlockedCompareExchange(&g_shutting_down, 0, 0) != 0) return;

    process_hotkeys();

    PerfConfig cfg;
    EnterCriticalSection(&g_cfg_lock);
    cfg = g_cfg;
    LeaveCriticalSection(&g_cfg_lock);

    uintptr_t ped = read_local_ped_fast();
    if (ped == 0) {
        g_last_qpc.QuadPart = 0;
        if (g_pending.active) cancel_pending_teleport("cancelled (no player ped)");
        return;
    }

    if (is_game_paused_fast()) {
        /* Pause/map open: don't skew frame-time EMA; wait until unpaused to execute warps */
        g_last_qpc.QuadPart = 0;
        return;
    }

    ULONGLONG now_ms = GetTickCount64();

    /* 1. Handle manual F6 or Auto-TP waypoint teleport (only touch VirtualQuery here) */
    if (cfg.waypoint_teleport_enabled && g_sig_wp_tp_ok &&
        (g_want_tp || cfg.auto_tp_waypoint || g_pending.active)) {
        uintptr_t tp_ped = read_local_ped();
        if (tp_ped == 0) {
            g_want_tp = false;
            if (g_pending.active) cancel_pending_teleport("cancelled (no player ped)");
        } else {
            uintptr_t veh = read_current_vehicle(tp_ped);
            uintptr_t entity = tp_ped;
            bool in_veh = (veh != 0);

            if (g_want_tp) {
                g_want_tp = false;
                float wx = 0.0f, wy = 0.0f;
                if (read_player_waypoint(&wx, &wy)) {
                    begin_waypoint_teleport(tp_ped, entity, in_veh, wx, wy);
                } else {
                    mod_logf("F6 pressed: no active map waypoint pin");
                }
            } else if (cfg.auto_tp_waypoint && !g_pending.active) {
                float wx = 0.0f, wy = 0.0f;
                if (read_player_waypoint(&wx, &wy)) {
                    bool is_new = !g_auto_latched ||
                                  (sqrtf((wx - g_auto_last_x) * (wx - g_auto_last_x) +
                                         (wy - g_auto_last_y) * (wy - g_auto_last_y)) >= 3.0f);
                    if (is_new) {
                        g_auto_latched = true;
                        g_auto_last_x = wx;
                        g_auto_last_y = wy;
                        AlignedVec4 ppos = {{0}};
                        if (safe_read_bytes(tp_ped + OFF_ENT_POS, &ppos, sizeof(ppos)) &&
                            valid_xy(ppos.v[0], ppos.v[1])) {
                            float dx = wx - ppos.v[0];
                            float dy = wy - ppos.v[1];
                            if (sqrtf(dx * dx + dy * dy) > 20.0f) {
                                begin_waypoint_teleport(tp_ped, entity, in_veh, wx, wy);
                            }
                        }
                    }
                } else {
                    g_auto_latched = false;
                }
            }

            if (g_pending.active) {
                step_pending_waypoint(tp_ped, entity);
            }
        }
    }

    /* 2. Frame Timing (Moving Average + EMA), Dynamic Population & Frame-Time LOD */
    update_frame_timing(&cfg);
    step_population(&cfg, now_ms);
    step_dynamic_lod(&cfg, ped, now_ms);

    /* 3. Periodic 30s status heartbeat */
    if (g_last_status_ms == 0) g_last_status_ms = now_ms;
    if (now_ms - g_last_status_ms >= 30000ULL) {
        g_last_status_ms = now_ms;
        mod_logf("Status: peds=%u/%u(mult=%.2f) vehs=%u/%u(mult=%.2f) in_veh=%d ma16=%.1fms ema=%.1f/%.1fms pscale=%.2f lod=%.2f",
                 g_last_peds, g_last_peds_max, g_last_ped_mult,
                 g_last_vehs, g_last_vehs_max, g_last_veh_mult,
                 g_in_vehicle_cached ? 1 : 0,
                 g_ma_ms, g_ema_fast_ms, g_ema_ms, g_pop_pressure_scale, g_cur_lod);
    }
}

static void perf_opt_tick_detour(void) {
    if (g_orig_loop_fn) g_orig_loop_fn();
    if (InterlockedCompareExchange(&g_tick_busy, 1, 0) == 0) {
        perf_opt_on_tick();
        InterlockedExchange(&g_tick_busy, 0);
    }
}

/* --------------------------------------------------------------------------
 * Initialization, Signature Discovery & Clean Shutdown
 * -------------------------------------------------------------------------- */

static bool verify_all_capabilities(uintptr_t base) {
    g_base = base;
    g_orig_loop_fn = (loop_orig_fn)(base + RVA_LOOP_ORIG_TARGET);

    g_static_ptrs_ok =
        is_readable_range((const void*)(base + RVA_LOCAL_PLAYER_PED), 8) &&
        is_readable_range((const void*)(base + RVA_CURRENT_VEHICLE), 8) &&
        is_readable_range((const void*)(base + RVA_PED_POOL), 8) &&
        is_readable_range((const void*)(base + RVA_VEHICLE_POOL), 8);

    g_sig_pause_ok =
        check_sig(base, RVA_PAUSE_PROLOGUE, SIG_PAUSE_PROLOGUE, sizeof(SIG_PAUSE_PROLOGUE)) &&
        is_readable_range((const void*)(base + RVA_PAUSE_FLAG_1), 2);

    g_sig_lod_ok = check_sig(base, RVA_OVERRIDE_LOD, SIG_OVERRIDE_LOD, sizeof(SIG_OVERRIDE_LOD));
    if (g_sig_lod_ok) g_override_lod = (override_lod_fn)(base + RVA_OVERRIDE_LOD);

    g_sig_wp_mgr_ok = check_sig(base, RVA_WAYPOINT_MGR_READ, SIG_WAYPOINT_MGR_READ, sizeof(SIG_WAYPOINT_MGR_READ));
    if (g_sig_wp_mgr_ok) {
        int32_t disp = 0;
        memcpy(&disp, (const void*)(base + RVA_WAYPOINT_MGR_READ + 3u), sizeof(disp));
        g_wp_mgr_global = (uintptr_t)((intptr_t)(base + RVA_WAYPOINT_MGR_READ + 7u) + (intptr_t)disp);
    }

    bool hm_ok   = check_sig(base, RVA_HEIGHTMAP_HEIGHT, SIG_HEIGHTMAP_HEIGHT, sizeof(SIG_HEIGHTMAP_HEIGHT));
    bool foc_ok  = check_sig(base, RVA_FOCUS_SET_POS, SIG_FOCUS_SET_POS, sizeof(SIG_FOCUS_SET_POS));
    bool col_ok  = check_sig(base, RVA_COLLISION_REQ_AT, SIG_COLLISION_REQ_AT, sizeof(SIG_COLLISION_REQ_AT));
    bool gz_ok   = check_sig(base, RVA_GROUND_Z, SIG_GROUND_Z, sizeof(SIG_GROUND_Z));
    bool tp_ok   = check_sig(base, RVA_PED_TELEPORT, SIG_PED_TELEPORT, sizeof(SIG_PED_TELEPORT));
    bool vel_ok  = check_sig(base, RVA_SET_ENTITY_VEL, SIG_SET_ENTITY_VEL, sizeof(SIG_SET_ENTITY_VEL));

    if (foc_ok) {
        int32_t disp = 0;
        memcpy(&disp, (const void*)(base + RVA_FOCUS_SET_POS + 2u), sizeof(disp));
        g_focus_struct_addr = (uintptr_t)((intptr_t)(base + RVA_FOCUS_SET_POS + 10u) + (intptr_t)disp);
        if (!is_writable_range((const void*)g_focus_struct_addr, 0x30u)) {
            foc_ok = false;
            g_focus_struct_addr = 0;
        }
    }

    if (g_sig_wp_mgr_ok && hm_ok && foc_ok && col_ok && gz_ok && tp_ok && vel_ok) {
        g_heightmap_height = (heightmap_height_fn)(base + RVA_HEIGHTMAP_HEIGHT);
        g_focus_set_pos    = (focus_set_pos_fn)(base + RVA_FOCUS_SET_POS);
        g_collision_req    = (collision_req_fn)(base + RVA_COLLISION_REQ_AT);
        g_ground_z         = (ground_z_fn)(base + RVA_GROUND_Z);
        g_ped_teleport     = (ped_teleport_fn)(base + RVA_PED_TELEPORT);
        g_set_entity_vel   = (set_entity_vel_fn)(base + RVA_SET_ENTITY_VEL);
        g_sig_wp_tp_ok = true;
    }

    int ped_mult_cnt = 0, veh_mult_cnt = 0;
    for (int i = 0; i < 6; ++i) {
        const float* p = (const float*)(base + RVA_PED_DENSITY_MULTS[i]);
        if (is_writable_range(p, sizeof(float)) && isfinite(*p) && *p >= 0.0f && *p <= 10.0f) {
            g_ped_mult_ok[i] = true;
            ++ped_mult_cnt;
        }
    }
    for (int i = 0; i < 2; ++i) {
        const float* p = (const float*)(base + RVA_VEH_DENSITY_MULTS[i]);
        if (is_writable_range(p, sizeof(float)) && isfinite(*p) && *p >= 0.0f && *p <= 10.0f) {
            g_veh_mult_ok[i] = true;
            ++veh_mult_cnt;
        }
    }
    g_pools_ok = g_static_ptrs_ok && ped_mult_cnt > 0 && veh_mult_cnt > 0;

    mod_logf("Signatures: hook=OK pause=%s lod=%s waypoint=%s (mgr=%s hm=%s foc=%s col=%s gz=%s tp=%s vel=%s) pools=%s (ped=%d/6 veh=%d/2)",
             g_sig_pause_ok ? "OK" : "FAIL",
             g_sig_lod_ok ? "OK" : "FAIL",
             g_sig_wp_tp_ok ? "OK" : "FAIL",
             g_sig_wp_mgr_ok ? "OK" : "FAIL",
             hm_ok ? "OK" : "FAIL",
             foc_ok ? "OK" : "FAIL",
             col_ok ? "OK" : "FAIL",
             gz_ok ? "OK" : "FAIL",
             tp_ok ? "OK" : "FAIL",
             vel_ok ? "OK" : "FAIL",
             g_pools_ok ? "OK" : "FAIL",
             ped_mult_cnt, veh_mult_cnt);

    return true;
}

static bool install_loop_hook(uintptr_t base) {
    uint8_t* callsite = (uint8_t*)(base + RVA_LOOP_CALLSITE);
    if (!check_sig(base, RVA_LOOP_CALLSITE, SIG_LOOP_CALLSITE, sizeof(SIG_LOOP_CALLSITE))) {
        return false;
    }

    void* tramp = alloc_near((uintptr_t)callsite, 4096u);
    if (!tramp) {
        mod_logf("ERROR: alloc_near failed near 0x%p", (void*)callsite);
        return false;
    }

    emit_abs_jmp((uint8_t*)tramp, (const void*)perf_opt_tick_detour);

    DWORD old_tramp_prot = 0;
    if (!VirtualProtect(tramp, 4096u, PAGE_EXECUTE_READ, &old_tramp_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), tramp, 4096u);

    intptr_t rel = (intptr_t)tramp - (intptr_t)(callsite + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }

    int32_t orig_rel32 = 0;
    memcpy(&orig_rel32, callsite + 1, sizeof(orig_rel32));
    int32_t new_rel32 = (int32_t)rel;

    DWORD old_prot = 0, dummy = 0;
    if (!VirtualProtect(callsite + 1, 4u, PAGE_EXECUTE_READWRITE, &old_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }
    InterlockedExchange((volatile LONG*)(void*)(callsite + 1), (LONG)new_rel32);
    VirtualProtect(callsite + 1, 4u, old_prot, &dummy);
    FlushInstructionCache(GetCurrentProcess(), callsite + 1, 4u);

    g_trampoline_page = tramp;
    g_callsite_rel32_addr = callsite + 1;
    g_orig_callsite_rel32 = orig_rel32;
    g_hook_installed = 1;

    mod_logf("Hook installed cleanly at RVA 0x%08llX (callsite=0x%p tramp=0x%p)",
             (unsigned long long)RVA_LOOP_CALLSITE, (void*)callsite, tramp);
    return true;
}

static void uninstall_loop_hook(void) {
    if (!g_hook_installed || !g_callsite_rel32_addr) return;
    DWORD old_prot = 0, dummy = 0;
    if (VirtualProtect(g_callsite_rel32_addr, 4u, PAGE_EXECUTE_READWRITE, &old_prot)) {
        InterlockedExchange((volatile LONG*)(void*)g_callsite_rel32_addr, (LONG)g_orig_callsite_rel32);
        VirtualProtect(g_callsite_rel32_addr, 4u, old_prot, &dummy);
        FlushInstructionCache(GetCurrentProcess(), g_callsite_rel32_addr, 4u);
    }
    g_hook_installed = 0;
}

static void set_data_dir(const char* dir) {
    snprintf(g_data_dir, sizeof(g_data_dir), "%s", dir);
    size_t len = strlen(g_data_dir);
    while (len > 0 && (g_data_dir[len - 1] == '\\' || g_data_dir[len - 1] == '/')) {
        g_data_dir[--len] = '\0';
    }
    CreateDirectoryA(g_data_dir, NULL);
    snprintf(g_ini_path, sizeof(g_ini_path), "%s\\perf_opt.ini", g_data_dir);
    snprintf(g_log_path, sizeof(g_log_path), "%s\\perf_opt.log", g_data_dir);
}

static void init_paths_from_module(HMODULE hmod) {
    char path[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameA(hmod, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        set_data_dir(".\\perf_opt");
        return;
    }
    char* slash1 = strrchr(path, '\\');
    char* slash2 = strrchr(path, '/');
    char* slash = (slash1 > slash2) ? slash1 : slash2;
    if (slash) *slash = '\0';
    char data_dir[MAX_PATH];
    snprintf(data_dir, sizeof(data_dir), "%s\\perf_opt", path);
    set_data_dir(data_dir);
}

static DWORD WINAPI init_worker_proc(LPVOID param) {
    (void)param;
    mod_logf("perf_opt.dll v4.0 initializing (data_dir=%s)", g_data_dir);
    QueryPerformanceFrequency(&g_qpc_freq);
    load_ini();
    mod_logf("Config: enabled=%d wp_tp=%d auto_tp=%d dyn_pop=%d(per_frame=%d ped %d..%d -> %.2f..%.2f, veh %d..%d -> %.2f..%.2f, ma_slow=%.1fms/%df rec=%df) dyn_lod=%d(foot %.2f..%.2f, veh %.2f..%.2f, target=%.1fms)",
             g_cfg.enabled, g_cfg.waypoint_teleport_enabled, g_cfg.auto_tp_waypoint,
             g_cfg.dynamic_population, g_cfg.per_frame_pop_clamp,
             g_cfg.ped_low_count, g_cfg.ped_soft_cap, g_cfg.ped_base_density, g_cfg.ped_min_density,
             g_cfg.veh_low_count, g_cfg.veh_soft_cap, g_cfg.veh_base_density, g_cfg.veh_min_density,
             g_cfg.pop_slow_ms, g_cfg.pop_slow_frames, g_cfg.pop_recover_frames,
             g_cfg.dynamic_lod, g_cfg.lod_min, g_cfg.lod_max, g_cfg.veh_lod_min, g_cfg.veh_lod_max,
             g_cfg.target_frame_ms);

    uintptr_t base = 0;
    for (int attempt = 0; attempt < 600; ++attempt) {
        if (InterlockedCompareExchange(&g_shutting_down, 0, 0) != 0) return 0;
        base = find_game_image_base();
        if (base != 0) break;
        if (attempt == 0) mod_logf("Waiting for game image mapping...");
        Sleep(50u);
    }

    if (base == 0) {
        mod_logf("ERROR: game image matching loop signature was not found within 30s");
        return 1;
    }

    mod_logf("Found game image at base=0x%llX", (unsigned long long)base);
    verify_all_capabilities(base);

    if (!install_loop_hook(base)) {
        mod_logf("ERROR: failed installing loop hook at 0x%08llX", (unsigned long long)RVA_LOOP_CALLSITE);
        return 1;
    }

    return 0;
}

static void shutdown_mod(void) {
    InterlockedExchange(&g_shutting_down, 1);
    cancel_pending_teleport("cancelled (DLL unload)");
    uninstall_loop_hook();

    /* Briefly wait if main tick was inside perf_opt_on_tick */
    for (int i = 0; i < 50; ++i) {
        if (InterlockedCompareExchange(&g_tick_busy, 0, 0) == 0) break;
        Sleep(5u);
    }

    if (g_trampoline_page) {
        VirtualFree(g_trampoline_page, 0, MEM_RELEASE);
        g_trampoline_page = NULL;
    }
    if (g_cfg_lock_init) {
        DeleteCriticalSection(&g_cfg_lock);
        g_cfg_lock_init = false;
    }
    AcquireSRWLockExclusive(&g_log_lock);
    if (g_log_file != INVALID_HANDLE_VALUE) {
        CloseHandle(g_log_file);
        g_log_file = INVALID_HANDLE_VALUE;
    }
    ReleaseSRWLockExclusive(&g_log_lock);
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        InitializeCriticalSection(&g_cfg_lock);
        g_cfg_lock_init = true;
        set_default_config(&g_cfg);
        init_paths_from_module(hinstDLL);
        HANDLE t = CreateThread(NULL, 0, init_worker_proc, NULL, 0, NULL);
        if (t) CloseHandle(t);
    } else if (fdwReason == DLL_PROCESS_DETACH) {
        InterlockedExchange(&g_shutting_down, 1);
        if (!lpvReserved) {
            shutdown_mod();
        } else {
            cancel_pending_teleport("cancelled (process exit)");
            AcquireSRWLockExclusive(&g_log_lock);
            if (g_log_file != INVALID_HANDLE_VALUE) {
                CloseHandle(g_log_file);
                g_log_file = INVALID_HANDLE_VALUE;
            }
            ReleaseSRWLockExclusive(&g_log_lock);
        }
    }
    return TRUE;
}
