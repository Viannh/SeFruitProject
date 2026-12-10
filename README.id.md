<p align="center">
  <img src="assets/logo.png" alt="SeFruitProject Logo" width="220" />
</p>

<h1 align="center">SeFruitProject</h1>

<p align="center">
  <b>Plug-and-Play · Build Optimal 6 GB VRAM · Mod Native C · Launcher Telemetri GPU</b><br/>
  <i>Download → Klik dua kali <code>Play-SeFruitProject.cmd</code> → Langsung main 50–60 FPS (FSR FG 2x), bahkan di laptop 6 GB VRAM!</i>
</p>

<p align="center">
  <b>🌐 Bahasa:</b> &nbsp;<a href="README.md"><b>🇬🇧 English</b></a> &nbsp;|&nbsp; <b>🇮🇩 Bahasa Indonesia</b>
</p>

<p align="center">
  <a href="https://github.com/Viannh/SeFruitProject/releases/latest">
    <img src="https://img.shields.io/badge/⬇_Download_Latest_Release-Windows_x64_Siap_Main-ff3f9e?style=for-the-badge&logo=github" alt="Download Latest Release" />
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
> **Penafian Hukum:**  
> Repositori ini **TIDAK mengandung file game, executable game, aset, maupun savegame berhak cipta**. Anda wajib memiliki salinan file game (`game_scarlett_master.exe`) sendiri secara legal. Lisensi: **GPL-3.0-or-later** ([`LICENSE`](LICENSE)).

---

## 📊 Bukti Performa & Benchmark Nyata (Log Telemetri Asli)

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
| + **Neo Pack (`CARD_RESERVE` + `RECORD_PRIORITY` + `RT_COUNTS`)** | `2.487` *(Interior RT 401 MB)* | `5,53 ms` avg | `29,21` (`30,0` / `30,0`) | `~58,4–60 FPS` | `0,00 ms` | `5.772 MiB` (`223 MiB` free) | `9,1 dtk` |
| **v1.1.0 (`VODKA v0.5.0` CPU Waves 1–8 + `perf_opt` v3 + Intel XeSS 3.0.2 FG 2x)** | `3.195` *(Max `7.297`)* | `7,30 ms` avg (-34,3%) | `33,91` (`31,0` / `60,0`) | `~65–71,4 FPS` XeSS FG 2x | Med `0,90 ms` | `5.872 MiB` (`123 MiB` free) | ~10 dtk |
| **v1.1.2 (`VODKA v0.5.1` Hotfix + 936p Medium + Draw Distance Penuh `LOD 1.00`)** | **`5.227`** *(Max `8.064`)* | **`7,57 ms` (`1,449 µs/draw`!)** | **`31,69` (`32,0` / `34,8`)** | **`62,6–65,1 FPS` XeSS FG 2x** | **`0,45 ms` (-71%)** | `5.961 MiB` (`34 MiB` free) | **~10 dtk** |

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

- **🚀 Plug-and-Play Launcher ([`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd) + [`run-sefruit.ps1`](run-sefruit.ps1)):** Otomatis setup folder game, otomatis unduh runtime resmi SHA-256 (`D3D12`, `DLSS`, `FSR 3.1.6`, `SDL3`, `DLSS INT8`), atur NVIDIA Shader Heap, bersihkan aplikasi pemakan VRAM, dan rekam log telemetri GPU.
- **⚡ Engine Custom Build ([`SeFruitProject.exe`](SeFruitProject.exe) — Basis `VODKA v0.5.0` + `x86-64-v3` + Fat LTO):** Membawa **8 gelombang optimasi CPU `v0.5.0` (+27% City FPS, `-34,3%` CPU prep)**, **Intel XeSS 3.0.2 Frame Generation 2x** (jalan di GPU NVIDIA RTX & CPU AMD Ryzen — tembus **`65–71,4 FPS` aktual!**), fix objek hitam/pohon NVIDIA (`#109`), fix cahaya matahari RT indoor (`#66`), **preload compute pipeline + bar `"Loading pipeline cache"`** (0 stalls), dan **HUD FPS Transparan Tengah-Atas (`F9`)**.
- **🛡️ 2 Mod Native C Asli SeFruitProject:** [`mods/vram_guard.dll`](mods/vram_guard/src/vram_guard.c) (anti kolaps 3 FPS WDDM di 6 GB VRAM) & [`mods/perf_opt.dll`](mods/perf_opt/src/perf_opt.c) **v3** (Dynamic LOD dual-rate hysteresis otomatis jalan kaki vs nyetir + per-frame population clamp yang memangkas draw calls hingga `-35%` + `F6` Safe Waypoint Teleport).
- **🎛️ Preset 6 GB VRAM "Smart Trim" ([`data/7952987A/settings.ini`](data/7952987A/settings.ini)):** `1664×936` DLSS Perf INT8 Preset M + AMD FSR 3.1.6 FG 2x + 50 trim grafis presisi tanpa merusak visual utama.
- **🧩 Porting Patch Performa Zero-Cache-Rebuild dari LarpCity Neo:** `LARP_OPT_RECORD_PRIORITY=1`, `LARP_NEO_RT_COUNTS_ON_CARD=1`, `LARP_NEO_CARD_RESERVE=1` (`LARP_NEO_CARD_TRIM=0` agar tidak memicu micro-stutter eviksi tekstur), dan `LARP_ASYNC_PIPELINES=1`.

---

## 🎮 Cara Pakai & Penempatan Folder

### Di Mana Menaruh Folder `SeFruitProject`?
**Bebas ditaruh di folder terpisah mana saja** (misalnya `D:\SeFruitProject` atau `C:\Games\SeFruitProject`) — **TIDAK perlu ditaruh di dalam folder game!** Jangan menimpa folder game atau folder launcher lain.

```text
E:\FolderGameKu\GTA6\           <-- Folder game Anda (berisi game_scarlett_master.exe), bebas di drive mana saja
D:\SeFruitProject\              <-- Ekstrak SeFruitProject di folder terpisah mana saja
  ├── Play-SeFruitProject.cmd   <-- Klik dua kali ini untuk main!
  ├── SeFruitProject.exe
  ├── game-path.txt             <-- Otomatis dibuat saat pertama jalan (menyimpan alamat folder game Anda)
  └── cache\                    <-- Otomatis dibuat saat start pertama (atau copy folder cache\ kompatibel ke sini!)
```

### Langkah Menjalankan
1. Buka halaman **[Releases Terbaru](https://github.com/Viannh/SeFruitProject/releases/latest)**, unduh **`SeFruitProject-v1.0.2-win64.zip`**, lalu ekstrak ke folder terpisah mana saja (contoh `D:\SeFruitProject`).
2. *(Opsional — 0% Rebuild Cache)* Jika sebelumnya sudah punya folder `cache\` dari build upstream `v0.4.14` / `v0.4.15` di GPU & driver NVIDIA yang sama, tinggal **copy folder `cache\` tersebut ke `SeFruitProject\cache\`** agar langsung boot ~9 detik tanpa compile ulang shader!
3. Klik dua kali **[`Play-SeFruitProject.cmd`](Play-SeFruitProject.cmd)**.
4. Pada pemakaian pertama:
   - Jika folder game tidak berada tepat di sebelah folder `SeFruitProject` (`.\Game` atau `..\Game`), launcher akan meminta Anda menempel (*paste*) alamat folder yang berisi `game_scarlett_master.exe` **satu kali saja** (tersimpan di `game-path.txt`).
   - Script otomatis mengunduh & memverifikasi runtime resmi (~15 detik).
   - **Deteksi Cache Pintar (Anti Blackscreen):** Jika folder `cache\` masih kosong, launcher otomatis memakai `LARP_LAZY_PIPELINES=0` agar shader & pipeline di-*compile* di awal lengkap dengan *progress bar* (mencegah *blackscreen* / layar beku saat pertama kali main). Mulai sesi ke-2 (atau jika sudah menyalin `cache\` hangat), launcher otomatis beralih ke `LARP_LAZY_PIPELINES=1` (**boot cepat ~9 detik**)!
   - *(Ingin ganti lokasi folder game nanti? Hapus `game-path.txt` atau jalankan `run-sefruit.ps1 -ReconfigureGamePath`.)*

---

## ⌨️ Tombol Pintas (Hotkeys)

| Tombol | Fungsi |
|---|---|
| `F8` | Buka/Tutup **Menyoo DX12** trainer & Mission Launcher ([`joeplenty/menyoo-dx12`](https://github.com/joeplenty/menyoo-dx12)) *(tutup saat main agar FPS maksimal)* |
| `F9` | Ganti tampilan overlay performa (Off / Simple / Full) |
| `F10` | Menu pengaturan grafis live |
| `F6` | Teleport aman ke Waypoint peta (`perf_opt.dll`) |
| `Shift + F6` | Toggle Auto-Teleport saat menaruh Waypoint |
| `Alt + F6` | Toggle Dynamic Population Optimizer |
| `Ctrl + F11` | Reload `vram_guard.ini` & refresh reservasi VRAM |

---

## 🙏 Sumber & Kredit

Lihat rincian penuh di **[`CREDITS.md`](CREDITS.md)**:
- **Upstream Open-Source:** [larpcity/larp](https://github.com/larpcity/larp), [skuza-oss/vodka](https://github.com/skuza-oss/vodka), [larpcity/larpcity-neo](https://github.com/larpcity/larpcity-neo), [joeplenty/menyoo-dx12](https://github.com/joeplenty/menyoo-dx12), [outcome/VI-Ultrawide](https://github.com/outcome/VI-Ultrawide), [sdli1995/dlssg_for_sm86](https://github.com/sdli1995/dlssg_for_sm86).
- **Karya Asli SeFruitProject (`Viannh/SeFruitProject`):** `vram_guard.dll`, `perf_opt.dll`, integrasi patch Neo + build PGO `x86-64-v3`, preset 6 GB Smart Trim, dan *plug-and-play telemetry launcher*.
