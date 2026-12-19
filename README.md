<p align="center">
  <img src="assets/logo.png" alt="SeFruitProject Logo" width="220" />
</p>

<h1 align="center">SeFruitProject</h1>

<p align="center">
  <b>Plug-and-Play · 6 GB VRAM Optimized Compatibility Build · Native C Mods · GPU Telemetry Launcher</b><br/>
  <i>Download → Launch <code>SeFruitLauncher.exe</code> or <code>Play-SeFruitProject.cmd</code> → Play at 70–78 FPS @ 1080p (DLSS Balanced + XeSS FG 2x), even on 6 GB VRAM laptops!</i>
</p>

<p align="center">
  <b>🌐 Language:</b> &nbsp;<b>🇬🇧 English</b> &nbsp;|&nbsp; <a href="README.id.md"><b>🇮🇩 Bahasa Indonesia</b></a>
</p>

<p align="center">
  <a href="https://github.com/Viannh/SeFruitProject/releases/latest">
    <img src="https://img.shields.io/badge/⬇_Download_Latest_Release-v1.8.0_Windows_x64-ff3f9e?style=for-the-badge&logo=github" alt="Download Latest Release" />
  </a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-ff3f9e?style=for-the-badge" alt="GPL-3.0" />
  <img src="https://img.shields.io/badge/Engine-VODKA%20v0.8.1%20%2B%20SeFruit%20v1.8.0-22d3ee?style=for-the-badge" alt="VODKA v0.8.1 + v1.8.0" />
  <img src="https://img.shields.io/badge/GPU-NVIDIA%20RTX%206GB%2B%20%7C%20AMD%20%7C%20Intel-34d399?style=for-the-badge" alt="RTX 6GB+" />
  <img src="https://img.shields.io/badge/1080p_Sweet_Spot-DLSS%20Balanced%20%2B%20XeSS%20FG%202x%20(64--78%20FPS)-fbbf24?style=for-the-badge" alt="DLSS Balanced + XeSS FG 2x" />
  <img src="https://img.shields.io/badge/VRAM_Guard-Auto%20Smart%20Trim%20%2B%20F12%20Flush-a78bfa?style=for-the-badge" alt="Auto Smart Trim" />
</p>

---

> [!IMPORTANT]
> **Legal Disclaimer:**  
> This repository contains **NO copyrighted game files, game executables, assets, or savegames**. You must legally supply your own copy of `game_scarlett_master.exe`. Licensed under **GPL-3.0-or-later** ([`LICENSE`](LICENSE)).

---

## 📸 Live In-Game Testing Gallery (`v1.7.1 – v1.8.0` · RTX 3060 Laptop 6 GB · `1920×1080`)

All screenshots below were captured directly from live gameplay runs with the built-in performance overlay enabled on an **ASUS ROG Strix G513RM** (*AMD Ryzen 7 6800H · NVIDIA RTX 3060 Laptop 6 GB [5.0–5.1 GB WDDM budget] · 32 GB DDR5 · Windows 11*).

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/screenshots/v180_balanced_fg2x_airport.jpg" alt="v1.8.0 VODKA 0.8.1 1080p DLSS Balanced + XeSS FG 2x — 64 FPS (32 real), VRAM 4.8/5.0 GB" width="100%" /><br/>
      <b>🚀 Latest (v1.8.0 / VODKA 0.8.1): 1080p DLSS Balanced (<code>1120×624</code>) + XeSS FG 2x</b><br/>
      <code>64 FPS (32 real) · 1% low 20 · VRAM 4.8/5.0 GB · -90% hitches · flat frametime</code>
    </td>
    <td align="center" width="50%">
      <img src="assets/screenshots/v172_balanced_fg2x_street.jpg" alt="v1.7.2 1080p DLSS Balanced + XeSS FG 2x — 39 (78) FPS" width="100%" /><br/>
      <b>⭐ Open Street (v1.7.2): 1080p DLSS Balanced (<code>1120×624</code>) + XeSS FG 2x</b><br/>
      <code>39 (78) FPS · 25.6 ms · VRAM 5.0/5.1 GB</code>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/screenshots/v172_balanced_fg2x_garage.jpg" alt="1080p DLSS Balanced + Tex 1-down + XeSS FG 2x — 36 (73) FPS" width="100%" /><br/>
      <b>⭐ Recommended: Vice City Garage &amp; Foliage Sharpness</b><br/>
      <code>36 (73) FPS · 27.8 ms · Tex 1-down · VRAM 5.0/5.1 GB</code>
    </td>
    <td align="center" width="50%">
      <img src="assets/screenshots/v172_balanced_fg2x_city.jpg" alt="1080p DLSS Balanced Vice City Street — 37 (74) FPS" width="100%" /><br/>
      <b>⭐ Recommended: Vice City Street (Balanced + XeSS FG 2x)</b><br/>
      <code>37 (74) FPS · 26.9 ms · p95 33.3 ms · 0 Crashes</code>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/screenshots/v171_perf_fg2x_highway.jpg" alt="1080p DLSS Performance + XeSS FG 2x Highway — 37 (74) FPS" width="100%" /><br/>
      <b>Max Headroom Mode: 1080p DLSS Performance (<code>848×480</code>) + XeSS FG 2x</b><br/>
      <code>37 (74) FPS · 27.1 ms · VRAM 4.3/5.0 GB</code>
    </td>
    <td align="center" width="50%">
      <img src="assets/screenshots/v171_quality_native_rain.jpg" alt="1080p DLSS Quality Native FG OFF Vice City Rain — 30 FPS" width="100%" /><br/>
      <b>Native HD Rain Reflections: 1080p DLSS Quality · FG OFF</b><br/>
      <code>30 FPS Native · 33.6 ms · VRAM 5.1/5.1 GB (hit limit)</code>
    </td>
  </tr>
</table>

---

## 📊 Real-World Benchmarks & Verified A/B Telemetry

All metrics below are extracted directly from real `SeFruitProject` session logs and `nvidia-smi` CSVs on **Ryzen 7 6800H + RTX 3060 Laptop 6 GB** (`1920×1080`, warm shader cache).

### 0. `v1.8.0` (`VODKA v0.8.1` + Custom SeFruit) vs `v1.7.2` Live Comparison

Matched `1080p DLSS Balanced (1120×624)` + `DLSS INT8 m-perf` + `Tex 1-down` + `XeSS FG 2x` on heavy Vice City Airport world load (`~5,000–5,100 avg draws/frame`):

| Live Metric (RTX 3060 Laptop 6 GB) | **`v1.7.2`** (`VODKA v0.7.7`) | **`v1.8.0`** (`VODKA v0.8.1` + Custom SeFruit) | Verified Delta |
|---|---:|---:|---|
| **Avg Draws / frame (heavy)** | `5,012` (`3,843–6,043`) | **`5,116`** (`4,728–6,490`) | *Slightly heavier load* |
| **Base FPS (heavy avg / min–max)** | `30.34 FPS` (`27.8–33.8`) | **`32.48 FPS` (`31.4–33.6`)** | **`+2.14 FPS (+7.1%)` · min `+3.6 FPS`** |
| **XeSS FG 2x Shown FPS** | `63.73 FPS` (`>50ms: 56`, `>100ms: 4`) | **`65.25 FPS` (`>50ms: 14`, `>100ms: 0`)** | **`-75%` >50ms · `0` freezes >100ms** |
| **Frame Time (med / p95 / p99)** | `30.48 / 42.26 / 59.95 ms` | **`30.09 / 36.25 / 44.41 ms`** | **`p95 -14.2%` · `p99 -25.9%`** |
| **Worst Frame (`max_dt`)** | `178.1 ms` | **`73.9 ms`** | **`-58.5%` shorter worst frame** |
| **CPU Prepare** | `8.35 ms` (`1.666 ms/1k`) | **`5.43 ms` (`1.061 ms/1k`)** | **`-35.0%` (`-36.3%` per 1k draws)** |
| **Hitches ≥ 50 ms (heavy / all)** | `20` / `27` | **`2` / `9`** | **`-90%` heavy hitches (10× fewer!)** |
| **Peak VRAM (`nvidia-smi` / `card_mb`)** | `5,861 MiB` / `5,366 MB` | **`5,520 MiB` / `4,923 MB`** | **`-341 MiB Peak` / `-443 MB card_mb`** |
| **Live HUD 1% Low / Avg GPU Util** | `15 FPS` / `85.5%` | **`20 FPS` / `91.7%`** | **`+33%` 1% low · CPU bottleneck lifted** |

> [!TIP]
> **XeSS FG 2x vs DLSS-G SM86 2x (`dlssg_for_sm86 v0.4.3-bugfix2` + Streamline 2.14.16) on 6 GB VRAM:**  
> Live A/B testing confirmed `DLSS-G SM86 2x` boots cleanly with `hudless=true` and saves `-84 to -127 MB` VRAM (`PeakVRAM 5,777 vs 5,861 MiB`), while stock `XeSS FG 2x` remains smoother on 6 GB (`30.34 vs 28.68` base FPS, `p95 42.26 vs 49.32 ms`) and is kept as the default. `run-sefruit.ps1` now automatically enables `LARP_DLSS_INT8_FG=1` whenever you select `DLSS` as Frame Generator on RTX 20/30 GPUs.

### 1. `v1.7.1 – v1.7.2` Controlled A/B CPU-Prep & Multi-Worker `AsyncClose` Results

#### A. Steady Spawn (`1080p DLSS Performance + XeSS FG 2x` · `~3,300 draws/frame` · `shader_misses=0`)

| Configuration | Avg Draws | CPU Prepare (avg / range) | CPU Prep / 1k Draws | Copies | Base FPS (XeSS FG 2x) | `p95` / `p99` | Frames >50 ms | Steady Hitches |
|---|---:|---|---:|---:|---|---:|---:|---:|
| **A0** (`v1.7.0` baseline) | `3,262` | `5.30 ms` (`4.5–6.5`) | `1.625 ms` | `0.48 ms` | `38.01` (`76.15`) | `27.99 / 32.27 ms` | `1` | `0` |
| **B1** (3 `larp-gpu` CPU-prep patches, flags `0`) | `3,360` | `4.85 ms` (`4.4–5.3`) | **`1.443 ms` (-11.2%)** | `0.49 ms` | `37.37` (`74.99`) | `28.24 / 31.54 ms` | `1` | `0` |
| **B2 (`v1.7.1` Winner)** (`B1` + `ASYNC_CLOSE` + `CBV_REUSE` + `STRIPED_SWEEP`, `SUBMIT_AHEAD=0`) | `3,327` | **`3.79 ms` (`3.2–4.8`)** | **`1.139 ms` (-29.9%)** | **`0.30 ms` (-37.5%)** | `37.35` (`74.89`) | `28.17 /` **`30.94 ms`** | **`0`** | **`0`** |
| **B3** (`B2` + `LARP_SUBMIT_AHEAD=1`) | `3,402` | `4.14 ms` (`3.8–4.8`) | `1.217 ms` | `0.30 ms` | `36.43` (`73.28`) | `28.81 / 41.62 ms` *(regressed)* | `9` | `3` |

> [!NOTE]
> A/B testing proved `LARP_SUBMIT_AHEAD=1` regresses `p99` by **`+10.7 ms`** (`30.94 → 41.62 ms`) on 6 GB laptops because its single worker serialized `881` lists (`27.5 ms/frame`). `run-sefruit.ps1` therefore explicitly locks `LARP_SUBMIT_AHEAD=0` while preserving user A/B overrides cleanly.

#### B. Heavy Vice City 6★ Wanted Police Chaos (`~6,400–6,600 draws/frame`, `12,000+` draw spikes)

| Heavy Chaos Metric (Vice City · Jack of Hearts) | **A0 (`v1.7.0` baseline)** | **B2 (`v1.7.1` CPU-Prep)** | Verified Gain |
|---|---:|---:|---|
| **Peak Chaos Base FPS (`~6,400–6,600 draws`)** | `20.8 FPS` (`48.1 ms`) | **`29.2 – 29.9 FPS`** (`33.5–34.3 ms`) | **+8.4 to +9.1 FPS (+40% – +44%)** |
| **CPU Prepare (5 s avg at peak chaos)** | `18.8 ms` (`copies 0.8 ms`) | **`8.2 – 8.9 ms`** (`copies 0.6 ms`) | **-9.9 to -10.6 ms (-53%)** |
| **Worst Freeze at `~12,000+` Draws** | `258.9 ms` (`prep 205.9 ms`) | **`69.5 – 71.1 ms`** (`prep 10.9–12.8 ms`) | **3.6× shorter worst-case freeze** |
| **Steady Heavy Vice City Avg (`≥ 3,800 draws`)** | `32.43 FPS` (`avg 4,616 draws`) | **`34.34 FPS`** (`avg 5,119 draws`, +10.9% heavier) | **+1.91 FPS avg · +8.4 FPS min floor** |

#### C. `v1.7.2` Multi-Worker Lock-Free `AsyncClose` (`1080p DLSS Balanced + XeSS FG 2x`)

| Metric (`mod closing` in `host.rs`) | **`v1.7.1` (1-worker `larp-close`)** | **`v1.7.2` (2-worker + lock-free `waiters` + `CAP=256`)** | Verified Gain |
|---|---:|---:|---|
| **`AsyncClose stolen` / frame** | `38.70` | **`12.46 – 23.88`** | **-45% to -68% fewer main-thread steals** |
| **`AsyncClose join` latency** | `727.3 µs` | **`255 – 618 µs`** | **Up to -65% lower join overhead** |
| **Avg `thin_wait_ms` during hitches** | `33.55 ms` | **`20.85 ms`** | **-37.9% shorter hitch waits** |
| **Vice City Base FPS / XeSS FG 2x** | `35.75` (`72.95` FG) | **`37.92` (`72.9–78` FG)** | `0` crashes (`Exit: 0 (OK)`) |

---

### 2. 1080p Upscaler, Frame Gen & DLSS 5 Guide for 6 GB VRAM (Measured)

| 1080p Preset (`v1.7.1 – v1.7.2`, RTX 3060 6 GB) | Internal Res | Base FPS (City / Open) | Shown FPS (FG) | `p95 / p99` (City) | VRAM Status | Verdict |
|---|---|---:|---:|---:|---|---|
| **⭐ DLSS Balanced (`auto-int8`) + Tex 1-down + XeSS FG 2x** | `1120×624` (`0.58`) | `35.8 – 39.0` | **`73 – 78 FPS`** | **`33.3 / 43.4 ms`** | `5.0–5.2 / 5.1 GB` | **Best sharpness + 70+ FPS smooth (`0` crash)** |
| **DLSS Performance (`m-perf`) + Tex 1-down + XeSS FG 2x** | `848×480` (`0.44`) | `34.3 – 38.9` | `71 – 76 FPS` | `28.2–38.8 / 30.9–48.7 ms` | `4.3–5.3 / 5.1 GB` | **Lowest VRAM / best for long 6★ city chaos** |
| **DLSS Quality (`auto-int8`) + Tex 1-down + FG OFF (Native)** | `1280×720` (`0.67`) | `30.0 – 39.5` | `30 – 39.5 FPS` | `43.5 / 59.9 ms` (`40` hitches) | `5.1 / 5.1 GB` *(capped)* | Very sharp, but jittery uncapped (use **30 FPS cap** if native) |
| **DLSS Quality (`auto-int8`) + Tex 2-down + XeSS FG 2x** | `1280×720` (`0.67`) | `36.9` *(pre-crash)* | `74.7` *(pre-crash)* | `35.6 / 49.2 ms` | **`5.56 GB` OOM** | **Not recommended on 6 GB** (`0xC0000409` crash @ 156 s) |
| **DLSS 5 Neural Rendering (`openNR 310.9.16`)** | `50%` NR | — | — | — | Paused at `4.8–5.0 / 5.1 GB` | `exFAT` verified working (`v1.7.2`), but **needs 8–12 GB+ VRAM** (auto-paused on 6 GB) |

---

### 3. Full Historical Optimization Progression (`Generic Build → v1.7.2`)

<p align="center">
  <img src="assets/benchmark_progression.png" alt="SeFruitProject Verified A/B Performance Progression" width="100%" />
</p>

| Optimization Stage | Avg Draws / Frame | CPU Prep | Avg Base FPS | Frame Gen Shown | Peak VRAM | Warm Boot |
|---|---:|---:|---:|---:|---:|---:|
| Generic Build (Baseline, `936p`) | `5,727` | `1.952 µs/draw` | `23.14` | `~46.3 FPS` (FSR 2x) | `5,967 MiB` | ~7.5 min |
| + **PGO + Fat LTO + Coalesce + Async Compute (`936p`)** | `6,890` | `1.670 µs/draw` | `25.74` | `~51.5 FPS` (FSR 2x) | `5,971 MiB` | `9.5 s` |
| **v1.1.0 (`VODKA v0.5.0` + `perf_opt` v3 + XeSS FG 2x)** | `3,195` | `7.30 ms` avg | `33.91` | `~65–71.4 FPS` (XeSS 2x) | `5,872 MiB` | `~10 s` |
| **v1.1.2 (`VODKA v0.5.1` + `936p` Full `LOD 1.00`)** | `5,227` | `1.449 µs/draw` | `31.69` | `62.6–65.1 FPS` (XeSS 2x) | `5,961 MiB` | `~10 s` |
| **v1.7.0 (`VODKA v0.7.7` + Auto Smart Trim + `1080p` + Launcher v2.0.2)** | `3,262` | `5.30 ms` (`1.625 µs/draw`) | `38.01` | `76.15 FPS` (XeSS 2x) | `5,533 MiB` | `~15 s` |
| **v1.7.1 (`+` 3 `larp-gpu` CPU-Prep Patches + `B2` Flags @ `1080p`)** | `3,327` *(spawn)* / `5,119` *(6★ city)* | **`3.79 ms`** (`1.139 µs/draw` **-29.9%**) | `37.35` *(spawn)* / `34.34` *(6★ city)* | `74.9 FPS` *(0 frames >50 ms)* | `5,136 MiB` *(spawn)* | `~15 s` |
| **v1.7.2 (`+` 2-Worker Lock-Free `AsyncClose` + `exFAT` DLSS 5 NR + `1080p` Balanced)** | `4,546` *(city)* | **`6.22–6.32 ms`** (`stolen -45–68%`) | **`35.8 – 39.0`** | **`73 – 78 FPS`** (XeSS 2x) | `5,105 MB` `card_mb` | `~15 s` |

<details>
<summary><b>📋 View 57.4-Minute Nonstop Endurance Run (647 Windows · 0 Crashes · 0 Memory Leaks)</b></summary>

<p align="center">
  <img src="assets/marathon_57min_timeline.png" alt="SeFruitProject 57.4-Minute Nonstop Gameplay Telemetry" width="100%" />
</p>

| Time Window | Avg Base FPS | Min FPS | Avg Draws | CPU Prep | GPU Wait | Notes |
|---|---:|---:|---:|---:|---:|---|
| Minutes `0 – 10` | `27.16` | `19.4` | `4,656` | `9.32 ms` | `0.00 ms` | Smooth city start |
| Minutes `10 – 20` | `27.96` | `17.7` | `3,977` | `7.27 ms` | `0.04 ms` | Steady ~56 FPS FG 2x |
| Minutes `20 – 30` | `25.41` | `16.2` | `5,458` | `11.93 ms` | `0.67 ms` | Dense city load |
| Minutes `30 – 40` | `26.11` | `3.4` | `5,147` | `13.30 ms` | `0.42 ms` | 2 brief CPU loading transitions (~10 s total) |
| Minutes `40 – 50` | **`28.47`** | **`20.5`** | `3,711` | `6.99 ms` | `0.69 ms` | Strong late-session FPS |
| Minutes `50 – 57` | **`27.42`** | `18.4` | `4,039` | `7.75 ms` | `0.71 ms` | `Exit: 0 (OK)`, `0` FG errors, `0` pager refusals |

</details>

---

## ✨ What's Inside SeFruitProject (`v1.7.2`)

### Engine & Performance Patches (Zero Shader Rebuild — Preserves Warm `v0.7.7` Cache)
- **⚡ Rebased onto `VODKA v0.7.7`** (`VSH5`, BLAS compaction, 4 MB copy slabs, scoped barriers, batch detile, Intel XeSS FG 2x–4x, DLSS INT8, DualSense haptics/speaker/triggers, `mods/` loader).
- **🔥 `v1.7.1` Surgical `larp-gpu` CPU-Prep Patches:**
  - [`descriptor/host.rs`](src-engine/crates/larp-gpu/src/descriptor/host.rs): direct single-copy `HostHeap::copy_bundle` (`shadow → shader-visible`), cutting promoted descriptor-bundle copy work & D3D12 COM calls in half.
  - [`pipeline.rs`](src-engine/crates/larp-gpu/src/pipeline.rs): fast-path `OnceLock` `skip_hashes()` check in `pipeline::is_skipped` before dereferencing title pipeline + `#[inline]` on hot helpers.
  - [`draw.rs`](src-engine/crates/larp-gpu/src/draw.rs): batches `>= 2` non-owned vertex+index buffer refreshes under one `defer_refresh_batch` lock (keeping owned buffers on lock-free `held_lately`) + trims redundant stage-0 `sync_epochs` & `seen.textures_now` calls.
- **🚀 `v1.7.2` 2-Worker Lock-Free `AsyncClose` + `exFAT` DLSS 5 NR Fix:**
  - [`host.rs`](src-engine/crates/larp-gpu/src/host.rs): scales `LARP_ASYNC_CLOSE` to **2 `larp-close` workers** on ≥ 8-thread CPUs (EcoQoS throttling disabled), increases queue `CAP 128 → 256`, and adds a `SeqCst` lock-free `waiters` fast-path to skip `done_lock`/`notify_all()` on ~99% uncontended closes.
  - [`dlss/nr/runtime.rs`](src-engine/crates/larp-gpu/src/dlss/nr/runtime.rs): adds `GetFileInformationByHandle` fallback in `file_id()` so **DLSS 5 Neural Rendering (`openNR 310.9.16`)** passes handle verification on **`exFAT` / `FAT32`** drives while preserving full SHA-256 & path-pinning security.
- **🛡️ Auto Smart Trim & 1-Button VRAM Flush (`F12` / `L1+R1+Down`):**
  - Automatically guards 6 GB GPUs against WDDM VRAM collapse (`Calm → Guard → Trim`) and lets you trigger an instant manual heap flush mid-mission with `0` hitches.
- **🖥️ Modern Desktop Launcher (`SeFruitLauncher.exe` v2.0.2 + [`run-sefruit.ps1`](run-sefruit.ps1)):**
  - Auto-detects GPU vendor (NVIDIA / AMD / Intel) & VRAM tier (`≤ 6 GB` Smart Trim vs `8–12 GB+`), preserves caller A/B `LARP_*` overrides cleanly, auto-downloads & SHA-256 verifies official runtimes, and logs per-second GPU CSV telemetry (`runs/*.csv`, `results.md`).
- **🛠️ 2 Original Native C Mods (Full Source Included):**
  - **[`mods/vram_guard.dll`](mods/vram_guard/src/vram_guard.c)** — Dynamic WDDM VRAM residency & reservation guard (`IDXGIAdapter3::QueryVideoMemoryInfo`).
  - **[`mods/perf_opt.dll`](mods/perf_opt/src/perf_opt.c) (v4.0)** — Frame-time moving-average dynamic population clamp, wide hysteresis Dynamic LOD (`0.65–0.80`), and Safe Map Waypoint Teleport (`F6`) with live hot-reload (`Ctrl+F6`).

---

## 🎮 Quick Start (3 Steps)

### Requirements
- **OS:** Windows 10 / 11 64-bit
- **GPU:** NVIDIA RTX (6 GB+ VRAM recommended) · AMD Radeon / Intel Arc supported via FSR 3.1.6 & XeSS
- **CPU:** Modern x86-64 with AVX2 (Intel 4th Gen+ or AMD Ryzen)
- **Game:** Your own legal game directory containing `game_scarlett_master.exe`

### Folder Layout
**Extract `SeFruitProject` into its own separate folder anywhere on your PC** (e.g. `D:\SeFruitProject`) — **never extract over your game folder.**

```text
E:\MyGames\GTA6\                <-- Your existing game folder (contains game_scarlett_master.exe)
D:\SeFruitProject\              <-- Extract SeFruitProject anywhere in its own folder
  ├── SeFruitLauncher.exe       <-- Modern GUI Launcher (v2.0.2)
  ├── Play-SeFruitProject.cmd   <-- Or double-click directly to launch!
  ├── SeFruitProject.exe
  ├── game-path.txt             <-- Auto-created on 1st run (saves your game path)
  └── cache\                    <-- Auto-built on 1st run (warm boot ~15 s thereafter)
```

### Installation & Launch
1. Go to **[Latest Releases](https://github.com/Viannh/SeFruitProject/releases/latest)**, download the latest `SeFruitProject-v1.7.x-win64.zip`, and extract it into its own folder.
2. Run **`SeFruitLauncher.exe`** (or double-click [`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd)).
3. On first launch, point it once to your folder containing `game_scarlett_master.exe` — runtimes (`D3D12`, `DLSS`, `DLSS INT8`, `FSR 3.1.6`, `XeSS`, `SDL3`) and NVIDIA Shader Heap profile are configured automatically.
   - **Cold start (empty `cache\`):** compiles shaders upfront with a progress bar (`LARP_LAZY_PIPELINES=0`).
   - **Warm cache (2nd run onward):** automatically switches to fast boot (`LARP_LAZY_PIPELINES=1` + drawn-pipeline replay, **~15 s to menu**, `shader_misses=0`).

> [!TIP]
> To change your game path later, delete `game-path.txt` or run `powershell -ExecutionPolicy Bypass -File run-sefruit.ps1 -ReconfigureGamePath`.  
> For local A/B tuning, set any supported flag (`LARP_ASYNC_CLOSE`, `LARP_CBV_SCRATCH_REUSE`, `LARP_STRIPED_SWEEP`, `LARP_SUBMIT_AHEAD`, `LARP_THIN_THREADS`, `LARP_P11_SPLIT`, etc.) before running `run-sefruit.ps1` — caller overrides are preserved cleanly.

---

## ⌨️ In-Game Hotkeys

| Key | Action |
|---|---|
| `F12` *(or `L1 + R1 + Down`)* | Instant **Smart Trim VRAM Flush** (frees idle heaps mid-game, 0 restart) |
| `F9` | Cycle performance overlay (Off / Simple / Full) |
| `F10` | Live graphics settings menu (Upscaler, FG, Texture Detail, DLSS 5 NR, etc.) |
| `F6` | Safe collision-ready teleport to Map Waypoint (`perf_opt.dll`) |
| `Ctrl + F6` | Live hot-reload `perf_opt.ini` without restarting |
| `Ctrl + F11` | Hot-reload `vram_guard.ini` & refresh VRAM reservation |

---

## 🙏 Credits & Open-Source Attribution

See **[`CREDITS.md`](CREDITS.md)** for full license details and attribution:

- **[larpcity/larp](https://github.com/larpcity/larp)** — Core Xbox Series → Windows compatibility layer (`GPL-3.0-or-later`)
- **[skuza-oss/vodka](https://github.com/skuza-oss/vodka)** — Upstream fork basis (`v0.7.7`, XeSS FG, DLSS INT8, DLSS 5 NR framework, DualSense, `mods/` loader)
- **[larpcity/larpcity-neo](https://github.com/larpcity/larpcity-neo)**, **[outcome/VI-Ultrawide](https://github.com/outcome/VI-Ultrawide)**, **[sdli1995/dlssg_for_sm86](https://github.com/sdli1995/dlssg_for_sm86)**, **[clshortfuse/openNR](https://github.com/clshortfuse/openNR)**
- **Original SeFruitProject work (`Viannh/SeFruitProject`):** `v1.7.1–v1.7.2` `larp-gpu` CPU-prep & 2-worker lock-free `AsyncClose` patches, `exFAT` DLSS 5 NR verification fix, Auto Smart Trim & `F12` flush, `vram_guard.dll`, `perf_opt.dll`, 6 GB Smart Trim preset, `SeFruitLauncher.exe` v2.0.2, and plug-and-play telemetry launcher.
