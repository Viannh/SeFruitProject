<p align="center">
  <img src="assets/logo.png" alt="SeFruitProject Logo" width="220" />
</p>

<h1 align="center">SeFruitProject</h1>

<p align="center">
  <b>Plug-and-Play · 6 GB VRAM Optimized Compatibility Build · Native C Mods · GPU Telemetry Launcher</b><br/>
  <i>Dirancang supaya pengguna tinggal Download → Klik <code>Play-SeFruitProject.cmd</code> → Langsung Main di 50–60 FPS (FG 2x) bahkan di laptop/PC 6 GB VRAM!</i>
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
> **Legal Disclaimer / Penafian:**  
> Repositori ini **TIDAK mengandung file game, executable game, aset, maupun savegame berhak cipta**. Anda wajib memiliki salinan file game (`game_scarlett_master.exe`) sendiri secara legal. Seluruh kode engine didistribusikan di bawah lisensi **GPL-3.0-or-later** ([`LICENSE`](LICENSE)).

---

## 📊 Bukti Performa & Benchmark Nyata (Real Telemetry Logs)

Seluruh grafik dan angka di bawah ini direkam langsung dari sesi bermain nyata pada **ASUS ROG Strix G513RM** (*AMD Ryzen 7 6800H · NVIDIA RTX 3060 Laptop 6 GB · 32 GB DDR5 · Windows 11 · `1664×936` DLSS Performance INT8 Preset M + AMD FSR 3.1.6 FG 2x*).

### 1. Progres Optimasi A/B (FPS, Efisiensi CPU per Draw Call, & Keamanan 6 GB VRAM)

<p align="center">
  <img src="assets/benchmark_progression.png" alt="SeFruitProject Verified A/B Performance Progression" width="100%" />
</p>

| Tahap Optimasi | Avg Draws / Frame | CPU Prep per Draw | Avg Base FPS (Median / Max) | FSR FG 2x | Avg GPU Wait | Peak VRAM (Min Free) | Warm Boot |
|---|---:|---:|---|---|---:|---:|---:|
| Generic Build (Baseline) | `5.727` | `1,952 µs/draw` | `23,14` (`22,9` / `30,0`) | `~46,3 FPS` | `0,27 ms` | `5.967 MiB` (`28 MiB`) | ~7,5 mnt |
| + `LARP_LAZY_PIPELINES=1` | `5.031` | `1,949 µs/draw` | `25,54` (`25,6` / `27,9`) | `~51,1 FPS` | `0,00 ms` | `5.826 MiB` (`169 MiB`) | ~9 dtk |
| + **PGO + Fat LTO + Coalesce + Async Compute** | `6.890` *(+37% lebih padat)* | `1,670 µs/draw` **(-14,3%)** | `25,74` (`25,6` / `29,0`) | `~51,5 FPS` | `0,00 ms` | `5.971 MiB` (`24 MiB`) | **9,5 dtk** |
| + **6 GB Smart Trim (`settings.ini`)** | `6.671` | **`1,649 µs/draw` (-15,5%)** | `26,43` (`26,8` / `29,7`) | `~52,9–59,4 FPS` | **`0,00 ms`** | `5.962 MiB` (`33 MiB`) | **9,5 dtk** |
| **57,4-Menit Marathon Nonstop** | `4.499` *(Max `9.851`)* | `9,43 ms` avg | **`27,09` (`27,9` / `30,9`)** | **`~54,2–60 FPS`** | **Med `0,00 ms`** | `5.943 MiB` (`52 MiB`) | **9,5 dtk** |
| + **Neo Pack (`CARD_RESERVE` + `TRIM` + `RECORD_PRIORITY` + `RT_COUNTS`)** | `2.487` *(Interior RT 401 MB)* | `5,53 ms` avg | **`29,21` (`30,0` / `30,0`)** | **`~58,4–60 FPS`** | **`0,00 ms`** | **`5.772 MiB` (`223 MiB` free!)** | **9,1 dtk** |

---

### 2. Uji Ketahanan 57,4 Menit Nonstop (`647` Jendela 5-Detik · `0` Crash · `0` WDDM Collapse)

<p align="center">
  <img src="assets/marathon_57min_timeline.png" alt="SeFruitProject 57.4-Minute Nonstop Gameplay Telemetry" width="100%" />
</p>

<details>
<summary><b>📋 Lihat Rincian Stabilitas per 10 Menit (Nol Memory Leak / Nol Degradasi)</b></summary>

| Rentang Sesi | Avg Base FPS | Min FPS | Avg Draws | CPU Prep | GPU Wait | Catatan |
|---|---:|---:|---:|---:|---:|---|
| Menit `0 – 10` | `27,16` | `19,4` | `4.656` | `9,32 ms` | `0,00 ms` | Lancar, nol stutter |
| Menit `10 – 20` | `27,96` | `17,7` | `3.977` | `7,27 ms` | `0,04 ms` | Stabil ~56 FPS FG 2x |
| Menit `20 – 30` | `25,41` | `16,2` | `5.458` | `11,93 ms` | `0,67 ms` | Zona kota padat |
| Menit `30 – 40` | `26,11` | `3,4` | `5.147` | `13,30 ms` | `0,42 ms` | 2 momen transisi loading CPU (~10 dtk total) |
| Menit `40 – 50` | **`28,47`** | **`20,5`** | `3.711` | `6,99 ms` | `0,69 ms` | Tetap prima mendekati jam pertama |
| Menit `50 – 57` | **`27,42`** | `18,4` | `4.039` | `7,75 ms` | `0,71 ms` | `Exit: 0 (OK)`, `0` FSR FG errors, `0` pager refusals |

</details>

---

## ✨ Fitur Utama SeFruitProject

### 1. Karya Asli & Racikan SeFruitProject
- **🚀 Plug-and-Play Launcher ([`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd) + [`run-sefruit.ps1`](run-sefruit.ps1)):**
  - Otomatis menanyakan folder game (`game_scarlett_master.exe`) satu kali di awal (`game-path.txt`).
  - Otomatis mengunduh & memverifikasi SHA-256 seluruh runtime resmi (**D3D12 Agility SDK, NVIDIA DLSS, AMD FSR 3.1.6, SDL3, DLSS INT8**) saat pertama kali dibuka.
  - Otomatis menerapkan profil NVIDIA Shader Heap (`SeFruitProject.exe nvprofile`).
  - Otomatis menutup aplikasi *background* pemakan VRAM (browser, emulator, overlay) sebelum mulai + mencatat telemetri GPU (`runs/*.csv`, `results.md`).
- **⚡ Engine Custom Build ([`SeFruitProject.exe`](SeFruitProject.exe) — `x86-64-v3` + PGO + Fat LTO):**
  - Dikompilasi dengan **Profile-Guided Optimization (PGO)** dari profil gameplay 3D hingga `10.140 draws/frame` + **Fat LTO** + target portabel `x86-64-v3` (kompatibel di semua CPU modern Intel Gen 4+ & AMD Ryzen Zen 1–5).
  - Mengaktifkan `LARP_COALESCE_SENDS=1`, `LARP_ASYNC_COMPUTE=1`, dan `LARP_LAZY_PIPELINES=1`.
- **🛡️ 2 Mod Native C Asli SeFruitProject (dengan Source Code Lengkap):**
  - **[`mods/vram_guard.dll`](mods/vram_guard/src/vram_guard.c)** — Pelindung residensi VRAM D3D12 (`RESIDENCY_PRIORITY_MAXIMUM` pada RT/DS heap + `SetVideoMemoryReservation`) untuk mencegah kolaps 3 FPS WDDM pada GPU 6 GB.
  - **[`mods/perf_opt.dll`](mods/perf_opt/src/perf_opt.c)** — Pengatur dinamis kepadatan ped/kendaraan, LOD scaler, dan **Safe Waypoint Teleport (`F6`)**.
- **🎛️ Preset 6 GB VRAM "Smart Trim" ([`data/7952987A/settings.ini`](data/7952987A/settings.ini)):**
  - `1664×936` · **DLSS Performance Preset M (INT8)** + **AMD FSR 3.1.6 FG 2x** (Streamline dinonaktifkan untuk mencegah bug `result=39` agar FG 2x tetap jalan normal).
  - 50 opsi *trim* terkalibrasi (batas tekstur ped/kendaraan, refleksi, SSRO, bayangan lokal, VRS) sambil mempertahankan ketajaman tekstur, bayangan matahari, dan GI.
- **🧩 Porting 4 Patch Performa Zero-Cache-Rebuild dari LarpCity Neo:**
  - `LARP_OPT_RECORD_PRIORITY=1` — menaikkan *recording threads* ke `THREAD_PRIORITY_HIGHEST` (efektif di CPU ≤ 8 core).
  - `LARP_NEO_RT_COUNTS_ON_CARD=1` — memindahkan buffer hitung Ray Tracing ke VRAM lokal kartu.
  - `LARP_NEO_CARD_RESERVE=1` & `LARP_NEO_CARD_TRIM=1` — reservasi VRAM WDDM (`2.741 MB` terkunci) + *trim* mip cadangan saat melewati target.
  - `LARP_ASYNC_PIPELINES=1` — mengurangi *freeze* panjang saat pipeline baru muncul di tengah gameplay.

---

## 🎮 Cara Pakai (3 Langkah Langsung Main)

### Persyaratan
- **OS:** Windows 10 / 11 64-bit
- **GPU:** NVIDIA RTX (direkomendasikan 6 GB+ VRAM)
- **CPU:** x86-64 dengan AVX2 (Intel Gen 4+ / AMD Ryzen)
- **Game:** Folder game pribadi Anda yang berisi `game_scarlett_master.exe`

### Langkah Instalasi
1. **Download / Clone** repo ini:
   - Klik **Code → Download ZIP** lalu ekstrak (misal ke `D:\SeFruitProject`), **atau**:
     ```bash
     git clone https://github.com/Viannh/SeFruitProject.git
     ```
2. **Klik dua kali [`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd)**.
3. Pada pemakaian pertama:
   - Masukkan lokasi folder game yang berisi `game_scarlett_master.exe` (otomatis disimpan di `game-path.txt`).
   - Tunggu ~15 detik sementara script mengunduh runtime resmi (D3D12, DLSS, FSR, SDL3, DLSS INT8) dan mengatur NVIDIA Shader Heap — lalu **game langsung terbuka!**

> [!TIP]
> Ingin ganti lokasi folder game? Hapus file `game-path.txt` atau jalankan `powershell -ExecutionPolicy Bypass -File run-sefruit.ps1 -ReconfigureGamePath`.  
> Ingin *compile* ulang `SeFruitProject.exe` khusus CPU Anda sendiri (`-C target-cpu=native`)? Jalankan [`scripts/build-sefruit.cmd`](scripts/build-sefruit.cmd) `native`.

---

## ⌨️ Tombol Pintas (Hotkeys)

| Tombol | Fungsi |
|---|---|
| `F9` | Ganti mode overlay performa (Off / Simple / Full) |
| `F10` | Menu pengaturan grafis live |
| `F6` | Teleport aman ke Waypoint peta (`perf_opt.dll`) |
| `Shift + F6` | Toggle Auto-Teleport saat menaruh Waypoint |
| `Alt + F6` | Toggle Dynamic Population Optimizer |
| `Ctrl + F11` | Hot-reload `vram_guard.ini` & refresh reservasi VRAM |

---

## 🙏 Sumber & Kredit (Open-Source Attribution)

SeFruitProject berdiri di atas fondasi luar biasa dari komunitas open-source berikut — rincian penuh lisensi dan pemisahan karya asli ada di **[`CREDITS.md`](CREDITS.md)**:

- **[larpcity/larp](https://github.com/larpcity/larp)** — Core Xbox Series → Windows compatibility layer (`GPL-3.0-or-later`)
- **[skuza-oss/vodka](https://github.com/skuza-oss/vodka)** — Upstream fork basis (City CPU Pack, DualSense adaptive triggers, DLSS INT8 integration, `mods/` loader)
- **[larpcity/larpcity-neo](https://github.com/larpcity/larpcity-neo)** — Sumber patch performa zero-cache-rebuild (`#3751`, `#2335`, `0002`, `#2673`)
- **[outcome/VI-Ultrawide](https://github.com/outcome/VI-Ultrawide)** & **[sdli1995/dlssg_for_sm86](https://github.com/sdli1995/dlssg_for_sm86)**
- **Buatan Asli SeFruitProject (`Viannh/SeFruitProject`):** `vram_guard.dll`, `perf_opt.dll`, integrasi patch Neo + PGO `x86-64-v3` build, preset 6 GB VRAM Smart Trim, dan *plug-and-play telemetry launcher*.
