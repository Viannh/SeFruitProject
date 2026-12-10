<p align="center">
  <img src="assets/logo.png" alt="SeFruitProject Logo" width="220" />
</p>

<h1 align="center">SeFruitProject</h1>

<p align="center">
  <b>Plug-and-Play · 6 GB VRAM Optimized Compatibility Build · Native C Mods · GPU Telemetry Launcher</b><br/>
  <i>Download → Double-click <code>Play-SeFruitProject.cmd</code> → Play at 50–60 FPS (FSR FG 2x), even on 6 GB VRAM laptops!</i>
</p>

<p align="center">
  <b>🌐 Language:</b> &nbsp;<b>🇬🇧 English</b> &nbsp;|&nbsp; <a href="README.id.md"><b>🇮🇩 Bahasa Indonesia</b></a>
</p>

<p align="center">
  <a href="https://github.com/Viannh/SeFruitProject/releases/latest">
    <img src="https://img.shields.io/badge/⬇_Download_Latest_Release-Windows_x64_Ready--to--Play-ff3f9e?style=for-the-badge&logo=github" alt="Download Latest Release" />
  </a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-ff3f9e?style=for-the-badge" alt="GPL-3.0" />
  <img src="https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-22d3ee?style=for-the-badge" alt="Windows x64" />
  <img src="https://img.shields.io/badge/GPU-NVIDIA%20RTX%206GB%2B-34d399?style=for-the-badge" alt="NVIDIA RTX 6GB+" />
  <img src="https://img.shields.io/badge/Upscaler-DLSS%20INT8%20M%20%2B%20FSR%203.1.6%20FG%202x-fbbf24?style=for-the-badge" alt="DLSS + FSR FG 2x" />
  <img src="https://img.shields.io/badge/Build-x86--64--v3%20%2B%20PGO%20%2B%20Fat%20LTO-a78bfa?style=for-the-badge" alt="PGO + Fat LTO" />
</p>

---

> [!IMPORTANT]
> **Legal Disclaimer:**  
> This repository contains **NO copyrighted game files, game executables, assets, or savegames**. You must legally supply your own copy of `game_scarlett_master.exe`. Licensed under **GPL-3.0-or-later** ([`LICENSE`](LICENSE)).

---

## 📊 Real-World Benchmarks & Telemetry Proof

All charts and metrics below were captured directly from real gameplay logs on an **ASUS ROG Strix G513RM** (*AMD Ryzen 7 6800H · NVIDIA RTX 3060 Laptop 6 GB · 32 GB DDR5 · Windows 11 · `1664×936` DLSS Performance INT8 Preset M + AMD FSR 3.1.6 FG 2x*).

### 1. Verified A/B Optimization Progression (FPS, CPU Cost per Draw, & 6 GB VRAM Safety)

<p align="center">
  <img src="assets/benchmark_progression.png" alt="SeFruitProject Verified A/B Performance Progression" width="100%" />
</p>

| Optimization Stage | Avg Draws / Frame | CPU Prep per Draw | Avg Base FPS (Median / Max) | FSR FG 2x | Avg GPU Wait | Peak VRAM (Min Free) | Warm Boot |
|---|---:|---:|---|---|---:|---:|---:|
| Generic Build (Baseline) | `5,727` | `1.952 µs/draw` | `23.14` (`22.9` / `30.0`) | `~46.3 FPS` | `0.27 ms` | `5,967 MiB` (`28 MiB`) | ~7.5 min |
| + `LARP_LAZY_PIPELINES=1` | `5,031` | `1.949 µs/draw` | `25.54` (`25.6` / `27.9`) | `~51.1 FPS` | `0.00 ms` | `5,826 MiB` (`169 MiB`) | ~9 s |
| + **PGO + Fat LTO + Coalesce + Async Compute** | `6,890` *(+37% heavier)* | `1.670 µs/draw` **(-14.3%)** | `25.74` (`25.6` / `29.0`) | `~51.5 FPS` | `0.00 ms` | `5,971 MiB` (`24 MiB`) | **9.5 s** |
| + **6 GB Smart Trim (`settings.ini`)** | `6,671` | **`1.649 µs/draw` (-15.5%)** | `26.43` (`26.8` / `29.7`) | `~52.9–59.4 FPS` | **`0.00 ms`** | `5,962 MiB` (`33 MiB`) | **9.5 s** |
| **57.4-Minute Nonstop Marathon** | `4,499` *(Max `9,851`)* | `9.43 ms` avg | **`27.09` (`27.9` / `30.9`)** | **`~54.2–60 FPS`** | **Med `0.00 ms`** | `5,943 MiB` (`52 MiB`) | **9.5 s** |
| + **Neo Pack (`CARD_RESERVE` + `RECORD_PRIORITY` + `RT_COUNTS`)** | `2,487` *(Interior RT 401 MB)* | `5.53 ms` avg | `29.21` (`30.0` / `30.0`) | `~58.4–60 FPS` | `0.00 ms` | `5,772 MiB` (`223 MiB` free) | `9.1 s` |
| **v1.1.0 (`VODKA v0.5.0` CPU Waves 1–8 + `perf_opt` v3 + Intel XeSS 3.0.2 FG 2x)** | `3,195` *(Max `7,297`)* | `7.30 ms` avg (-34.3%) | `33.91` (`31.0` / `60.0`) | `~65–71.4 FPS` XeSS FG 2x | Med `0.90 ms` | `5,872 MiB` (`123 MiB` free) | ~10 s |
| **v1.1.2 (`VODKA v0.5.1` Hotfix + 936p Medium + Full Draw Distance `LOD 1.00`)** | **`5,227`** *(Max `8,064`)* | **`7.57 ms` (`1.449 µs/draw`!)** | **`31.69` (`32.0` / `34.8`)** | **`62.6–65.1 FPS` XeSS FG 2x** | **`0.45 ms` (-71%)** | `5,961 MiB` (`34 MiB` free) | **~10 s** |

---

### 2. 57.4-Minute Nonstop Endurance Run (`647` 5-Second Windows · `0` Crashes · `0` WDDM Collapses)

<p align="center">
  <img src="assets/marathon_57min_timeline.png" alt="SeFruitProject 57.4-Minute Nonstop Gameplay Telemetry" width="100%" />
</p>

<details>
<summary><b>📋 View 10-Minute Stability Breakdown (Zero Memory Leak / Zero Degradation)</b></summary>

| Time Window | Avg Base FPS | Min FPS | Avg Draws | CPU Prep | GPU Wait | Notes |
|---|---:|---:|---:|---:|---:|---|
| Minutes `0 – 10` | `27.16` | `19.4` | `4,656` | `9.32 ms` | `0.00 ms` | Smooth city start |
| Minutes `10 – 20` | `27.96` | `17.7` | `3,977` | `7.27 ms` | `0.04 ms` | Steady ~56 FPS FG 2x |
| Minutes `20 – 30` | `25.41` | `16.2` | `5,458` | `11.93 ms` | `0.67 ms` | Dense city load |
| Minutes `30 – 40` | `26.11` | `3.4` | `5,147` | `13.30 ms` | `0.42 ms` | 2 brief CPU loading transitions (~10 s total) |
| Minutes `40 – 50` | **`28.47`** | **`20.5`** | `3,711` | `6.99 ms` | `0.69 ms` | Strong late-session FPS |
| Minutes `50 – 57` | **`27.42`** | `18.4` | `4,039` | `7.75 ms` | `0.71 ms` | `Exit: 0 (OK)`, `0` FSR FG errors, `0` pager refusals |

</details>

---

## ✨ What's Inside SeFruitProject

### Original Work & Optimizations by SeFruitProject
- **🚀 Plug-and-Play Launcher ([`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd) + [`run-sefruit.ps1`](run-sefruit.ps1)):**
  - Prompts once for your game directory (`game_scarlett_master.exe`) and saves it locally to `game-path.txt`.
  - Automatically downloads & SHA-256 verifies all official runtimes on first launch (**Direct3D 12 Agility SDK, NVIDIA DLSS, AMD FSR 3.1.6, SDL3, DLSS INT8**).
  - Automatically applies the NVIDIA Driver Shader Heap profile (`SeFruitProject.exe nvprofile`).
  - Automatically cleans background VRAM-heavy apps (browsers, emulators, overlays) before launch and logs per-second GPU telemetry (`runs/*.csv`, `results.md`).
- **⚡ Custom Engine Build ([`SeFruitProject.exe`](SeFruitProject.exe) — `VODKA v0.5.0` Base + `x86-64-v3` + Fat LTO):**
  - Rebased onto **`VODKA v0.5.0`** (**+27% City CPU speedup** Waves 1–8, **Intel XeSS 3.0.2 Super Resolution & Frame Generation `2x–4x`**, NVIDIA black-objects/tree flicker fix `#109`, RT indoor sunlight leak fix `#66`, RTX 50 white cutscenes fix `PR #142`, and commit-headroom worker throttling `#129`) compiled with portable `x86-64-v3` + Fat LTO + `codegen-units=1`.
  - Enables `LARP_XESS_FG=2` (Intel XeSS 3.0.2 FG 2x — works on NVIDIA RTX GPUs & AMD CPUs with `65–71+ FPS` real shown pictures & `0.1 ms` XeLL latency!), `LARP_COALESCE_SENDS=1`, `LARP_ASYNC_COMPUTE=1`, and smart `LARP_LAZY_PIPELINES=1` with **eager compute-pipeline preloading** + **"Loading pipeline cache"** progress bar (0 mid-game compute stalls).
  - **Clean Top-Center Transparent Glass FPS HUD (`F9`):** Compact single-line translucent pill (`FPS (FG) | ms | 1% low`) centered cleanly above the compass (supports XeSS FG, FSR FG & DLSS FG); press `F9` to cycle Full Diagnostics or Off.
- **🛡️ 2 Original Native C Mods (with Full Source Code):**
  - **[`mods/vram_guard.dll`](mods/vram_guard/src/vram_guard.c)** — Standalone D3D12 WDDM residency & reservation guard (`RESIDENCY_PRIORITY_MAXIMUM` on RT/DS heaps + `SetVideoMemoryReservation`) engineered to stop the 3 FPS WDDM collapse on 6 GB GPUs.
  - **[`mods/perf_opt.dll`](mods/perf_opt/src/perf_opt.c) (v3)** — Standalone **dual-rate hysteresis Dynamic LOD** (context-aware on-foot `0.45–0.85` vs driving `0.36–0.78`), **per-frame population clamp** (mission-safe `0.05` floor, cuts ambient vehicles by `-50%` & draw calls by up to `-35%`), and **Safe Map Waypoint Teleport (`F6`)** with live hot-reload (`Ctrl+F6`).
- **🎛️ 6 GB VRAM "Smart Trim" Preset ([`data/7952987A/settings.ini`](data/7952987A/settings.ini)):**
  - `1664×936` · **DLSS Performance Preset M (INT8)** + **AMD FSR 3.1.6 FG 2x** (Streamline disabled to prevent the `result=39` FG drop bug so 2x FG stays rock solid).
  - 50 precision trims (ped/vehicle texture caps, reflection/SSRO/local-shadow trims, Ampere VRS) while preserving crisp visuals, main sun shadows, and global illumination.
- **🧩 Ported Zero-Cache-Rebuild Patches from LarpCity Neo:**
  - `LARP_OPT_RECORD_PRIORITY=1` — elevates command-list recording threads to `THREAD_PRIORITY_HIGHEST` (major win on ≤ 8-core CPUs).
  - `LARP_NEO_RT_COUNTS_ON_CARD=1` — moves the ray-tracing counts UAV from system RAM to device-local GPU VRAM.
  - `LARP_NEO_CARD_RESERVE=1` — locks a `2,741 MB` WDDM VRAM reservation so Windows never steals game VRAM (`LARP_NEO_CARD_TRIM=0` by default to prevent mid-game mip eviction micro-stutters).
  - `LARP_ASYNC_PIPELINES=1` — prevents multi-second stalls when new graphics pipelines appear mid-gameplay.

---

## 🎮 Quick Start (3 Steps)

### Requirements
- **OS:** Windows 10 / 11 64-bit
- **GPU:** NVIDIA RTX (6 GB+ VRAM recommended)
- **CPU:** Modern x86-64 with AVX2 (Intel 4th Gen+ or AMD Ryzen)
- **Game:** Your own legal game directory containing `game_scarlett_master.exe`

### Where to Place `SeFruitProject` (Folder Layout)
**You can extract `SeFruitProject` into ANY separate folder on your PC** (for example `D:\SeFruitProject` or `C:\Games\SeFruitProject`) — **it does NOT need to be placed inside your game folder!** Never extract it directly over your game directory or another compatibility layer folder.

```text
E:\MyGames\GTA6\                <-- Your existing game folder (contains game_scarlett_master.exe)
D:\SeFruitProject\              <-- Extract SeFruitProject ANYWHERE (keep it in its own folder)
  ├── Play-SeFruitProject.cmd   <-- Double-click this to play!
  ├── SeFruitProject.exe
  ├── game-path.txt             <-- Auto-created on 1st run (saves your custom game folder path)
  └── cache\                    <-- Auto-built on 1st run (or copy an existing compatible cache\ here!)
```

### Installation & Launch
1. **Download the ready-to-play package:**
   - Go to **[Latest Releases](https://github.com/Viannh/SeFruitProject/releases/latest)**, download **`SeFruitProject-v1.0.2-win64.zip`**, and extract it into its own folder anywhere (e.g. `D:\SeFruitProject`).
2. *(Optional — Skip First-Run Shader Compilation)* If you already have a `cache\` folder from a compatible upstream `v0.4.14` / `v0.4.15` build on the same NVIDIA GPU & driver, **copy that `cache\` folder into `SeFruitProject\cache\`** for **0% shader rebuild (~9 s warm boot)**!
3. **Double-click [`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd)**.
4. On first launch:
   - If your game isn't next to `SeFruitProject` (`.\Game` or `..\Game`), the launcher will ask you **once** to paste the folder path containing `game_scarlett_master.exe` (e.g. `E:\MyGames\GTA6`) and save it to `game-path.txt`.
   - Wait ~15 seconds while the script automatically fetches and SHA-256 verifies the official runtimes (D3D12, DLSS, FSR, SDL3, DLSS INT8) and configures NVIDIA Shader Heap.
   - **Smart Cold/Warm Cache Detection:** If your `cache\` folder is empty, the launcher automatically runs with `LARP_LAZY_PIPELINES=0` so shaders & pipelines compile upfront with a visible progress bar (preventing first-run blackscreens). From the 2nd launch onward (or if you copied a warm `cache\`), it automatically switches to `LARP_LAZY_PIPELINES=1` (**~9 s warm boot**)!

> [!TIP]
> To change your game path later, delete `game-path.txt` or run `powershell -ExecutionPolicy Bypass -File run-sefruit.ps1 -ReconfigureGamePath`.  
> Want to recompile `SeFruitProject.exe` tuned specifically for your CPU (`-C target-cpu=native`)? Clone the repo and run [`scripts/build-sefruit.cmd`](scripts/build-sefruit.cmd) `native`.

---

## ⌨️ In-Game Hotkeys

| Key | Action |
|---|---|
| `F8` | Toggle **Menyoo DX12** trainer & Mission Launcher ([`joeplenty/menyoo-dx12`](https://github.com/joeplenty/menyoo-dx12)) *(close when playing for peak FPS)* |
| `F9` | Cycle performance overlay (Off / Simple / Full) |
| `F10` | Live graphics settings menu |
| `F6` | Safe collision-ready teleport to Map Waypoint (`perf_opt.dll`) |
| `Shift + F6` | Toggle Auto-Teleport on Waypoint placement |
| `Alt + F6` | Toggle Dynamic Population Optimizer |
| `Ctrl + F11` | Hot-reload `vram_guard.ini` & refresh VRAM reservation |

---

## 🙏 Credits & Open-Source Attribution

SeFruitProject builds on the work of the open-source community — see **[`CREDITS.md`](CREDITS.md)** for full license details and attribution:

- **[larpcity/larp](https://github.com/larpcity/larp)** — Core Xbox Series → Windows compatibility layer (`GPL-3.0-or-later`)
- **[skuza-oss/vodka](https://github.com/skuza-oss/vodka)** — Upstream fork basis (City CPU Pack, DualSense adaptive triggers, DLSS INT8 integration, `mods/` loader)
- **[larpcity/larpcity-neo](https://github.com/larpcity/larpcity-neo)** — Source of zero-cache-rebuild performance patches (`#3751`, `#2335`, `0002`, `#2673`)
- **[joeplenty/menyoo-dx12](https://github.com/joeplenty/menyoo-dx12)** — Bundled Pure-Rust DirectX 12 trainer, Mission Launcher, & overlay (`F8`)
- **[outcome/VI-Ultrawide](https://github.com/outcome/VI-Ultrawide)** & **[sdli1995/dlssg_for_sm86](https://github.com/sdli1995/dlssg_for_sm86)**
- **Original SeFruitProject work (`Viannh/SeFruitProject`):** `vram_guard.dll`, `perf_opt.dll`, Neo patch integration + PGO `x86-64-v3` build, 6 GB VRAM Smart Trim preset, and plug-and-play telemetry launcher.
