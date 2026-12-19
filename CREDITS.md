# Credits, Attribution & Licenses — SeFruitProject

**SeFruitProject** is distributed under the **GNU General Public License v3.0 or later (GPL-3.0-or-later)** (see [`LICENSE`](LICENSE)).  
This repository contains **NO copyrighted game files, executables, assets, or savegames**.

---

## 1. Original Work by SeFruitProject (`Viannh/SeFruitProject`)

The following components, configurations, integrations, and native mods were created and tuned specifically for **SeFruitProject**:

- **`mods/vram_guard.dll` v2.0 (`mods/vram_guard/src/vram_guard.c`)** — Original standalone D3D12 WDDM VRAM residency & dynamic reservation guard (`D3D12_RESIDENCY_PRIORITY_MAXIMUM` protection for RT/DS heaps, dynamic 82–85% physical VRAM / WDDM budget reservation via `IDXGIAdapter3::QueryVideoMemoryInfo`, real `RegisterVideoMemoryBudgetChangeNotificationEvent` listener, and automatic OS RAM / WDDM pressure backoff).
- **`mods/perf_opt.dll` v4.0 (`mods/perf_opt/src/perf_opt.c`)** — Original standalone 16-frame moving-average frame-time driven smooth population ramp, dual-rate hysteresis Dynamic LOD controller (context-aware on-foot vs driving), per-frame population multiplier clamp, and safe collision-ready Map Waypoint Teleport (`F6`) with live `Ctrl+F6` hot-reload.
- **Top-Center Transparent Glass FPS HUD (`src-engine/crates/larp-gpu/src/overlay.rs`, `overlay/perf.rs`, `planes.rs`)** — Custom premultiplied-alpha glass pill FPS HUD (`FPS (FG) | ms | 1% low`, supporting XeSS FG, FSR FG, and DLSS FG) + Fast Boot `"Loading pipeline cache"` progress indicator.
- **Automatic Smart Trim & 1-Button VRAM Flush (`src-engine/crates/larp-gpu/src/smart_trim.rs`, `LARP_SMART_TRIM=1`)** — Real-time WDDM budget tier monitor (`Calm` / `Guard` >= 85% / `Emergency` >= 95%) that caps loose shadow-copy idle retention, drains all empty card heaps, purges kept mip cache, and exposes an instant in-game manual flush hotkey (`F12` or `L1 + R1 + D-Pad Down`) without restarting.
- **6 GB VRAM "Smart Trim" Preset (`data/7952987A/settings.ini`)** — Custom 50-option graphics & VRAM trim profile (`1664×936` / `1920×1080` DLSS Performance INT8 Preset M + XeSS 3.0.2 FG 2x, texture limits, reflection/SSRO/shadow trims) tuned for 6 GB RTX laptops/desktops.
- **Plug-and-Play Launcher & GPU Telemetry Suite (`Play-SeFruitProject.cmd`, `run-sefruit.ps1`, `Setup-Runtimes.cmd`, `scripts/build-sefruit.cmd`)** — First-run game-path setup, automatic official runtime fetcher, NVIDIA shader-heap profile runner, automatic background VRAM hog cleaner, and `nvidia-smi` telemetry logger.
- **Zero-Cache-Rebuild Patch Integration & PGO Build (`src-engine/crates/larp-gpu/src/neo.rs`, `neo/card.rs`, PGO + Fat LTO + `x86-64-v3`)** — Clean porting & integration of zero-cache-rebuild performance patches plus Profile-Guided Optimization (`PGO`) from live 3D gameplay.
- **Classic PC KB+M Profile (`controls.ini`)** — Ready-to-play PC keyboard & mouse mapping.

---

## 2. Upstream & Open-Source Sources

SeFruitProject builds on top of the incredible work of the open-source compatibility layer community:

- **LarpCity (`larpcity/larp`)** — Core Xbox Series → Windows D3D12 compatibility layer, HLE, shader translator, and pipeline cache (`GPL-3.0-or-later`).
  - Source: https://github.com/larpcity/larp
- **VODKA (`skuza-oss/vodka` `v0.8.1`)** — Upstream fork basis providing **v0.8.0–v0.8.1 parallelized subrender lighting/post-pass splits, worker-parallel command-list close, per-block descriptor RwLocks, batched promoted descriptor reads, recycled `HostList` fast path, 1,024-shard `texture_layout` CPU cache, single-pass mip-0 detiling, direct DirectStorage mip reads, NVIDIA Wave32 reflection fix (`LARP_PINGPONG_EXCHANGE` default off), 13 updated ray-query replacement shaders, NVIDIA NIS sharpening, translucent `F9` HUD + mouse-friendly `F10` menu, DualSense exact center fix, and launcher proxy-DLL isolation**, **v0.7.7 NVIDIA BLAS compaction, 4 MiB slot-reusing copy slabs (`Copies -448 MB`), 4 MiB RT slabs + stale RT table retirement (`RT -338 MB`), dynamic per-bin `Bind` spare caps (`-96 MB`), 16 MiB `CardGeometryTiles`, 0.5 s over-budget sparse tile unmap (`-917 MB` median VRAM & `-92.6%` fast-drive hitches), per-profile VSH5 shader digests, water transmission sharing (`#2585`), Photo Mode SDR/HDR10 PNGs & CPU hot-path Waves 1–3**, **v0.7.2–v0.7.6 VSH5 direct shader bindings (`fast-bcpack 0.2.0`), PIX-guided CPU prep & frame-pacing overhaul, NVIDIA DXCache warm-map, falling rain fix, 4-tab F10 menu, live HDR calibration & Auto Perf Alerts**, **v0.7.1 multi-config warm pipeline manifest (up to 8 graphics configs), 32-lane GPU particle wave-pairing fix, 2D/3D texture OOM preservation, 3D cloud texture fix, in-memory shader fallback on disk-write failure & opt-in sun-tile fix (from Whiskey `v0.1.1`)**, **v0.7.0 75%–200% resizable `F9` overlay slider, 240 FPS cap, DLSS 3.1/4.x FG & Reflex 2 Frame Warp improvements, pipeline stall watchdog & memory pressure indicator, and DirectStorage/streaming upgrades**, **v0.6.1–v0.6.2 aiming/zoom-in stutter fix (`73 ms -> 49 ms`, `#680`), nightclub lighting fix (`#663`/`#675`), precise DLSS render resolution & Series S DLAA, `dstorage/inflate_cache`, `residency.rs`, improved controller/driving/mouse controls & hot-reload bindings**, **v0.6.0 GPU texture detiling, sparse textures & VRAM compaction, cutscene/city pipeline preloading (adapted from `recompdev/tequila`), submit-ahead & direct heapfeed**, **v0.5.5 Warm Pipeline Manifest (`warm-manifest-v1.bin`) & red smoke fix (`#222`)**, **v0.5.0–v0.5.4 City CPU Speedup (`+27%`), Intel XeSS 3.0.2 FG 2x, XeSS+Reflex fix (`#224`), `<10 GB` VRAM residency fix (`#210`), and 32 GB compile RAM guard**, native DualSense adaptive triggers/haptics, DLSS INT8 integration, and `mods/` DLL loader (`GPL-3.0-or-later`).
  - Source: https://github.com/skuza-oss/vodka
- **LARP More Better (`larp-more-better/larp-more-better` `v0.6.3`, `e605cbd`) & `larp-frontier` (CuddlyBlanket)** — Source of 5 zero-cache-rebuild modules ported into `SeFruitProject` (`GPL-3.0-or-later`):
  - `viking_drop.rs` (`VIKING_PIPELINE_DROP_MS=3000` multi-frame grace for non-lasting graphics pipelines)
  - 4-tier native WDDM `ID3D12Device1::SetResidencyPriority` (`LARP_RESIDENCY_PRIORITY`)
  - `ramtrim.rs` (`LARP_RAM_TRIM` bounded 4 MiB / 2 ms cold driver-cache working-set trimmer)
  - `audio_device.rs` (`LARP_AUDIO_DEVICE_MS` shared-mode WASAPI anti-crackle buffer floor)
  - `haptics.rs` USB DualSense speaker routing (`LARP_DS_SPEAKER`, `Pad` mix group route 6)
  - Sources: https://github.com/larp-more-better/larp-more-better · https://git.gtahub.st/cuddlyblanket/larp-frontier
- **LarpCity Neo (`larpcity/larpcity-neo`) & Upstream PRs** — Source of the zero-cache-rebuild performance patches ported into `SeFruitProject`:
  - `LARP_OPT_RECORD_PRIORITY` (recording thread priority boost for ≤ 8-core CPUs — upstream PR `#3751`)
  - `LARP_NEO_RT_COUNTS_ON_CARD` (device-local VRAM ray-tracing counts buffer — upstream PR `#2335`)
  - `LARP_NEO_CARD_RESERVE` & `LARP_NEO_CARD_TRIM` (WDDM `SetVideoMemoryReservation` + over-target mip trimming — Neo patch `0002`)
  - `LARP_ASYNC_PIPELINES` (asynchronous non-lasting graphics pipeline creation in gameplay — upstream PR `#2673`)
  - Source: https://github.com/larpcity/larpcity-neo
- **Menyoo DX12 (`joeplenty/menyoo-dx12`)** — Pure-Rust DirectX 12/DXGI drop-in overlay (`dxgi.dll` v3.1.8 + `menyooStuff/`), trainer, Mission Launcher (145 missions + Skip Checkpoint), Object Spooner, and vehicle/world utilities (`F8` toggle). *(Note: close the Menyoo `F8` overlay while playing for peak FPS.)*
  - Source: https://github.com/joeplenty/menyoo-dx12
- **VI-Ultrawide (`outcome/VI-Ultrawide`)** — Built-in ultrawide support.
  - Source: https://github.com/outcome/VI-Ultrawide
- **DLSS INT8 Accelerator (`sdli1995/dlssg_for_sm86`)** — INT8 Preset M acceleration for Ampere (`sm86`, RTX 30xx) GPUs (downloaded automatically on first run via `scripts/get-runtimes.ps1`).
  - Source: https://github.com/sdli1995/dlssg_for_sm86
- **Official Redistributable Runtimes** (NOT bundled in git; downloaded directly from official publishers with SHA-256 & Authenticode verification via `scripts/get-runtimes.ps1`):
  - Microsoft Direct3D 12 Agility SDK (`1.620.2`)
  - NVIDIA DLSS (`310.9.16`)
  - AMD FidelityFX SDK / FSR (`3.1.6`)
  - Intel XeSS SDK (`3.0.2` — Super Resolution + XeSS Frame Generation + XeLL)
  - SDL3 (`3.4.20`)
- **D3D12 Memory Allocator (AMD)** — See [`licenses/D3D12MA-LICENSE.txt`](licenses/D3D12MA-LICENSE.txt) and [`licenses/D3D12MA-NOTICES.txt`](licenses/D3D12MA-NOTICES.txt).
