"use strict";

const T = window.__TAURI__;
const invoke = T.core.invoke;
const appWindow = T.window.getCurrentWindow();
const $ = (id) => document.getElementById(id);

const THEMES = ["ember", "obsidian", "sefruit", "zinc", "paper"];
const THEME_LABELS = { ember: "Ember", obsidian: "Obsidian", sefruit: "SeFruit", zinc: "Zinc", paper: "Paper" };

const PRESET_LAUNCH_DEFAULTS = {
  low: { resolution: "1280x720", upscaler_mode: "performance", frame_gen: "2x" },
  balanced: { resolution: "1664x936", upscaler_mode: "performance", frame_gen: "2x" },
  lockdown1080: { resolution: "1920x1080", upscaler_mode: "performance", frame_gen: "2x" },
  high: { resolution: "1920x1080", upscaler_mode: "quality", frame_gen: "2x" },
};

const I18N = {
  id: {
    nav_play: "Play",
    nav_settings: "Pengaturan",
    nav_mods: "Mods",
    nav_saves: "Saves",
    nav_system: "Sistem",
    nav_logs: "Logs",
    fact_gpu: "GPU",
    fact_cache: "Shader Cache",
    fact_runtimes: "Runtimes",
    fact_mods: "Mod Aktif",
    sec_vram_fit: "Perkiraan Muat VRAM",
    sec_presets: "Preset Grafik",
    sec_quick_gfx: "Grafik Cepat",
    sec_last_session: "Sesi Terakhir",
    all_settings: "Semua pengaturan",
    view_logs: "Buka log",
    recommended: "Disarankan",
    pre_low: "Low VRAM",
    pre_bal: "Balanced 936p",
    pre_1080: "1080p Smart Trim",
    pre_high: "High Quality",
    pre_low_desc: "Stabilitas maksimal untuk GPU 4-6 GB.",
    pre_bal_desc: "Sweet spot 6-8 GB dengan draw distance penuh.",
    pre_1080_desc: "1080p tajam & wajah HD, dikunci ketat di bawah 5.5 GB.",
    pre_high_desc: "Bayangan, refleksi & volumetrik tinggi (8 GB+).",
    lbl_resolution: "Resolusi",
    lbl_fps_cap: "Batas FPS",
    lbl_upscaler: "Upscaler",
    lbl_up_mode: "Mode Upscaler",
    lbl_fg: "Frame Generation",
    lbl_tex_detail: "Detail Tekstur",
    lbl_console: "Profil Konsol",
    lbl_display_mode: "Mode Layar",
    stab_picture: "Gambar & Upscaling",
    stab_hdrfx: "HDR & FX",
    stab_advanced: "Kualitas Lanjutan",
    stab_launcher: "Engine & Launcher",
    grp_display: "Layar & Profil",
    grp_upscaling: "Upscaling, Frame Gen & Latensi",
    grp_world: "Tekstur & Kepadatan Kota",
    desc_console: "Series S memakai VRAM dasar lebih hemat (~5.4 GB); Series X menambah ~0.3 GB.",
    desc_resolution: "Resolusi jendela output saat game dijalankan.",
    refresh: "Muat ulang",
    open_folder: "Buka folder",
    add_mod: "Tambah mod",
    create_backup: "Buat backup",
    launch_game: "Mainkan",
    stop_game: "Hentikan",
    running_game: "Sedang berjalan",
    saved: "Tersimpan",
    saving: "Menyimpan...",
    sub_play: "Ringkasan perangkat keras, estimasi VRAM, dan kontrol cepat.",
    sub_settings: "Perubahan ditulis ke launcher-settings.json & settings.ini (tekan F10 di game untuk ubah langsung).",
    sub_mods: "Aktifkan atau nonaktifkan file .dll/.asi di folder mods/ tanpa menghapusnya.",
    sub_saves: "Backup otomatis dibuat sebelum setiap proses restore save.",
    sub_system: "Folder game, paket runtime resmi (SHA-256), cache shader, dan diagnostik.",
    sub_logs: "Inspeksi logs/play.log dan arsip log sesi terakhir secara langsung.",
  },
  en: {
    nav_play: "Play",
    nav_settings: "Settings",
    nav_mods: "Mods",
    nav_saves: "Saves",
    nav_system: "System",
    nav_logs: "Logs",
    fact_gpu: "GPU",
    fact_cache: "Shader Cache",
    fact_runtimes: "Runtimes",
    fact_mods: "Active Mods",
    sec_vram_fit: "Approx. VRAM fit",
    sec_presets: "Graphics presets",
    sec_quick_gfx: "Quick graphics",
    sec_last_session: "Last session",
    all_settings: "All settings",
    view_logs: "View logs",
    recommended: "Recommended",
    pre_low: "Low VRAM",
    pre_bal: "Balanced 936p",
    pre_1080: "1080p Smart Trim",
    pre_high: "High Quality",
    pre_low_desc: "Maximum stability for 4-6 GB GPUs.",
    pre_bal_desc: "Classic 6-8 GB sweet spot with full draw distance.",
    pre_1080_desc: "Crisp 1080p & HD character tuned strictly under 5.5 GB.",
    pre_high_desc: "High fidelity shadows, reflections & volumetrics (8 GB+).",
    lbl_resolution: "Resolution",
    lbl_fps_cap: "FPS cap",
    lbl_upscaler: "Upscaler",
    lbl_up_mode: "Upscaler mode",
    lbl_fg: "Frame generation",
    lbl_tex_detail: "Texture detail",
    lbl_console: "Console profile",
    lbl_display_mode: "Display mode",
    stab_picture: "Picture & Upscaling",
    stab_hdrfx: "HDR & FX",
    stab_advanced: "Advanced Quality",
    stab_launcher: "Engine & Launcher",
    grp_display: "Display & Profile",
    grp_upscaling: "Upscaling, Frame Gen & Latency",
    grp_world: "Textures & World Density",
    desc_console: "Series S uses lower base VRAM (~5.4 GB); Series X adds ~0.3 GB base.",
    desc_resolution: "Output window resolution passed at launch.",
    refresh: "Refresh",
    open_folder: "Open folder",
    add_mod: "Add mod",
    create_backup: "Create backup",
    launch_game: "Play",
    stop_game: "Stop",
    running_game: "Running",
    saved: "Saved",
    saving: "Saving...",
    sub_play: "Hardware overview, live VRAM estimate, and quick launch controls.",
    sub_settings: "Changes write to launcher-settings.json & settings.ini (press F10 in game for live edits).",
    sub_mods: "Toggle .dll/.asi files in mods/ cleanly without deleting them.",
    sub_saves: "A safety backup is created automatically before every restore.",
    sub_system: "Game path, SHA-256 verified official runtimes, shader cache, and diagnostics.",
    sub_logs: "Inspect logs/play.log and archived session logs directly.",
  },
};

let state = {
  page: "play",
  stab: "picture",
  root: "",
  version: "2.0.0",
  engineOk: false,
  gameDir: null,
  settings: null,
  title: {},
  hw: null,
  cache: null,
  runtimes: null,
  mods: [],
  running: false,
  rawLog: "",
  logFilter: "all",
  lastTrimUndo: null,
};

function tr(key) {
  const lang = state.settings?.lang === "en" ? "en" : "id";
  return (I18N[lang] && I18N[lang][key]) || I18N.en[key] || key;
}

function applyLanguage() {
  const lang = state.settings?.lang === "en" ? "en" : "id";
  document.documentElement.lang = lang;
  $("btn-lang").textContent = lang.toUpperCase();
  document.querySelectorAll("[data-i18n]").forEach((el) => {
    const val = tr(el.dataset.i18n);
    if (val) el.textContent = val;
  });
  updatePageHeader();
  updateRunningUi();
}

function applyTheme(theme) {
  const valid = THEMES.includes(theme) ? theme : "ember";
  document.documentElement.dataset.theme = valid;
  $("tb-theme-name").textContent = THEME_LABELS[valid];
  document.querySelectorAll("[data-theme-pick]").forEach((b) => {
    b.classList.toggle("active", b.dataset.themePick === valid);
  });
}

// ------------------------------------------------------------ Toast & Modal
let toastTimer = 0;
function toast(msg, isErr = false) {
  const el = $("toast");
  el.textContent = msg;
  el.classList.toggle("err", isErr);
  el.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("show"), isErr ? 5500 : 2800);
}

let modalResolve = null;
function confirmBox(title, text, yesLabel = "Confirm") {
  return new Promise((resolve) => {
    modalResolve = resolve;
    $("modal-title").textContent = title;
    $("modal-text").textContent = text;
    $("modal-yes").textContent = yesLabel;
    $("modal").classList.add("show");
    $("modal-yes").focus();
  });
}
function closeModal(val) {
  $("modal").classList.remove("show");
  if (modalResolve) {
    const r = modalResolve;
    modalResolve = null;
    r(val);
  }
}
$("modal-yes").onclick = () => closeModal(true);
$("modal-no").onclick = () => closeModal(false);
$("modal").addEventListener("click", (e) => { if (e.target === $("modal")) closeModal(false); });
document.addEventListener("keydown", (e) => {
  if (e.key === "Escape" && $("modal").classList.contains("show")) closeModal(false);
});

function setSync(mode) {
  const pill = $("sync-pill");
  pill.classList.remove("saving", "saved");
  if (mode === "saving") {
    pill.textContent = tr("saving");
    pill.classList.add("saving");
  } else {
    pill.textContent = tr("saved");
    pill.classList.add("saved");
  }
}

function fmtStamp(s) {
  const m = /^(\d{4})(\d{2})(\d{2})-(\d{2})(\d{2})(\d{2})/.exec(s || "");
  return m ? `${m[3]}/${m[2]}/${m[1]} ${m[4]}:${m[5]}` : s;
}

function fmtDuration(sec) {
  const v = parseFloat(sec);
  if (!isFinite(v)) return "-";
  const h = Math.floor(v / 3600), m = Math.floor((v % 3600) / 60), s = Math.round(v % 60);
  return h ? `${h}h ${m}m` : m ? `${m}m ${s}s` : `${s}s`;
}

// ------------------------------------------------------------ VODKA VRAM Fit Model
function calcOutputCost(res) {
  const m = /^(\d+)x(\d+)$/.exec(res || "");
  if (!m) return 0;
  const pixels = Number(m[1]) * Number(m[2]);
  if (pixels <= 1_557_504) return -25; // <= 936p saves ~0.25 GB vs 1080p baseline
  if (pixels <= 2_073_600) return 0;   // 1080p baseline
  if (pixels <= 3_686_400) return Math.round((pixels - 2_073_600) * 55 / 1_612_800);
  return 55 + Math.round((pixels - 3_686_400) * 65 / 4_608_000);
}

function evaluateVramFit() {
  const hw = state.hw;
  const s = state.settings;
  const ini = state.title || {};
  if (!hw || !s || !hw.vram_gb) {
    return { ready: false };
  }

  const total = Math.round(hw.vram_gb * 100);
  const budget = Math.round((hw.usable_vram_gb || hw.vram_gb * 0.86) * 100);
  const isNvidia = hw.gpu_vendor === "nvidia";
  const isSeriesX = s.console === "series-x";
  const texDetail = ini.texture_detail || "1 level down";
  const is6gbLockdown = hw.vram_gb <= 6.5 && s.resolution === "1920x1080" && s.upscaler_mode === "performance" && s.upscaler !== "off";

  // Base footprint mirrors VODKA budget.rs adjusted for SeFruit's verified 6 GB mip/heap trim.
  let base = isSeriesX ? 535 : 505;
  if (texDetail === "1 level down") base -= 55;
  else if (texDetail === "2 levels down") base -= 95;
  if (is6gbLockdown) base -= 20;

  const segments = [];
  let est = 0;
  const add = (id, label, cost) => {
    if (cost <= 0) return;
    est += cost;
    segments.push({ id, label, gb: cost / 100 });
  };

  add("base", isSeriesX ? "Series X" : "Series S", Math.max(320, base));

  const outDelta = calcOutputCost(s.resolution);
  if (outDelta > 0) add("resolution", s.resolution, outDelta);
  else if (outDelta < 0) {
    segments[0].gb = Math.max(3.0, (est + outDelta) / 100);
    est = Math.round(segments[0].gb * 100);
  }

  if (s.upscaler !== "off") {
    const modeCost = s.upscaler_mode === "native" ? 45
      : s.upscaler_mode === "ultra quality" ? 30
      : s.upscaler_mode === "quality" ? 18
      : s.upscaler_mode === "balanced" ? 8 : 0;
    add("upscaler_mode", "Upscaler", modeCost);
  }

  const fgCost = s.frame_gen === "2x" ? 42 : s.frame_gen === "3x" ? 58 : s.frame_gen === "4x" ? 72 : 0;
  add("frame_gen", `FG ${s.frame_gen}`, fgCost);

  if (isNvidia && s.frame_warp) add("frame_warp", "Frame Warp", 25);
  if (isNvidia && ini.ray_reconstruction === "on") add("ray_reconstruction", "Ray Recon.", 90);

  const heavyVisuals =
    (ini.reflection_quality === "high" ? 18 : 0) +
    (ini.volumetrics_quality === "high" ? 14 : 0) +
    (ini.rt_local_shadows === "high" ? 15 : 0);
  add("visuals", "High RT/Refl", heavyVisuals);

  const over = est > budget;
  const tight = !over && est + 35 >= budget;
  const verdict = over ? "over" : tight ? "tight" : "fits";

  const reasons = [];
  if (over) {
    reasons.push(`Est. ${(est / 100).toFixed(2)} GB exceeds usable budget (${(budget / 100).toFixed(2)} GB). Risk of stutter or texture drop.`);
  } else if (tight) {
    reasons.push(`Tight headroom (${((budget - est) / 100).toFixed(2)} GB spare). Keep background apps closed.`);
  }
  if (isNvidia && (hw.gpu_arch === "ampere" || hw.gpu_arch === "turing") && s.upscaler === "dlss" && s.dlss_int8 === "off" && (s.dlss_preset === "M" || s.dlss_preset === "L")) {
    reasons.push(`DLSS Preset ${s.dlss_preset} without INT8 is heavy on ${hw.gpu_arch}. Enable DLSS INT8 or switch to Preset K.`);
  }

  // Compute safe trim actions if over budget.
  const trimActions = [];
  if (over) {
    if (ini.ray_reconstruction === "on") trimActions.push({ kind: "ini", key: "ray_reconstruction", value: "off" });
    if (s.frame_warp) trimActions.push({ kind: "launch", key: "frame_warp", value: false });
    if (s.console === "series-x") trimActions.push({ kind: "launch", key: "console", value: "series-s" });
    if (texDetail === "full") trimActions.push({ kind: "ini", key: "texture_detail", value: "1 level down" });
    if (s.upscaler_mode === "native" || s.upscaler_mode === "ultra quality" || s.upscaler_mode === "quality") {
      trimActions.push({ kind: "launch", key: "upscaler_mode", value: "performance" });
    }
    if (ini.reflection_quality === "high") trimActions.push({ kind: "ini", key: "reflection_quality", value: "low" });
    if (ini.volumetrics_quality === "high") trimActions.push({ kind: "ini", key: "volumetrics_quality", value: "low" });
    if (s.resolution === "3840x2160" || s.resolution === "3440x1440" || s.resolution === "2560x1440") {
      trimActions.push({ kind: "launch", key: "resolution", value: "1920x1080" });
    }
    if (s.frame_gen === "3x" || s.frame_gen === "4x") trimActions.push({ kind: "launch", key: "frame_gen", value: "2x" });
  }

  return {
    ready: true,
    verdict,
    estGb: est / 100,
    budgetGb: budget / 100,
    totalGb: total / 100,
    segments,
    reasons,
    trimActions,
  };
}

function renderVramFit() {
  const fit = evaluateVramFit();
  const containers = [$("play-fit-meter"), $("set-fit-meter")];
  if (!fit.ready) {
    containers.forEach((c) => { c.innerHTML = '<div class="empty-inline">Detecting GPU memory...</div>'; });
    $("play-fit-hint").innerHTML = "";
    return;
  }

  const scale = Math.max(fit.estGb, fit.totalGb, 1);
  const pct = (gb) => (100 * gb / scale).toFixed(2);
  const shades = [82, 54, 96, 65, 90, 48];
  const parts = fit.segments.map((seg, i) =>
    `<i style="width:${pct(seg.gb)}%;--shade:${shades[i % shades.length]}%" title="${seg.label}: ${seg.gb.toFixed(2)} GB"></i>`
  ).join("");
  const legend = fit.segments.map((seg, i) =>
    `<span style="--shade:${shades[i % shades.length]}%">${seg.label} <b>${seg.gb.toFixed(2)} GB</b></span>`
  ).join("");
  const reasonsHtml = fit.reasons.map((r) => `<div class="fit-reason">${r}</div>`).join("");

  const html = `
    <div class="fit-meter ${fit.verdict}">
      <div class="fit-summary">
        <strong>${fit.verdict === "over" ? "Over usable VRAM" : fit.verdict === "tight" ? "Tight VRAM headroom" : "Fits comfortably"}</strong>
        <span>${fit.estGb.toFixed(2)} / ${fit.budgetGb.toFixed(2)} GB usable (${fit.totalGb.toFixed(1)} GB physical)</span>
      </div>
      <div class="fit-track" style="--limit:${pct(fit.budgetGb)}%">${parts}</div>
      <div class="fit-legend">${legend}</div>
      ${reasonsHtml}
    </div>`;
  containers.forEach((c) => { c.innerHTML = html; });

  const hintBox = $("play-fit-hint");
  if (fit.verdict === "over" && fit.trimActions.length > 0) {
    hintBox.innerHTML = `
      <div class="fit-hint over">
        <span>Your settings exceed the usable VRAM budget (${fit.budgetGb.toFixed(2)} GB). Trim heavy options automatically?</span>
        <button type="button" class="btn sm primary" id="btn-trim-fit">Trim to fit</button>
      </div>`;
    $("btn-trim-fit").onclick = () => runTrimToFit(fit.trimActions);
  } else if (state.lastTrimUndo) {
    hintBox.innerHTML = `
      <div class="fit-hint">
        <span>Settings trimmed to fit usable VRAM.</span>
        <button type="button" class="link-btn" id="btn-undo-fit">Undo</button>
      </div>`;
    $("btn-undo-fit").onclick = runUndoTrim;
  } else {
    hintBox.innerHTML = "";
  }

  $("ab-fit").textContent = `Est. ${fit.estGb.toFixed(2)} / ${fit.budgetGb.toFixed(2)} GB usable VRAM`;
}

async function runTrimToFit(actions) {
  const undoLaunch = {};
  const undoIni = [];
  const applyIni = [];
  for (const a of actions) {
    if (a.kind === "launch") {
      undoLaunch[a.key] = state.settings[a.key];
      state.settings[a.key] = a.value;
    } else {
      undoIni.push([a.key, state.title[a.key] || "default"]);
      applyIni.push([a.key, a.value]);
    }
  }
  state.lastTrimUndo = { launch: undoLaunch, ini: undoIni };
  try {
    setSync("saving");
    state.settings = await invoke("save_settings", { settings: state.settings });
    if (applyIni.length) {
      state.title = await invoke("set_title_settings_batch", { pairs: applyIni });
    }
    setSync("saved");
    renderAllSettings();
    toast("Trimmed graphics settings to fit VRAM.");
  } catch (e) {
    toast(String(e), true);
  }
}

async function runUndoTrim() {
  if (!state.lastTrimUndo) return;
  const { launch, ini } = state.lastTrimUndo;
  Object.assign(state.settings, launch);
  state.lastTrimUndo = null;
  try {
    setSync("saving");
    state.settings = await invoke("save_settings", { settings: state.settings });
    if (ini.length) {
      state.title = await invoke("set_title_settings_batch", { pairs: ini });
    }
    setSync("saved");
    renderAllSettings();
    toast("Restored previous settings.");
  } catch (e) {
    toast(String(e), true);
  }
}

// ------------------------------------------------------------ Navigation
function updatePageHeader() {
  const titles = {
    play: tr("nav_play"),
    settings: tr("nav_settings"),
    mods: tr("nav_mods"),
    saves: tr("nav_saves"),
    system: tr("nav_system"),
    logs: tr("nav_logs"),
  };
  $("page-title").textContent = titles[state.page] || state.page;
  $("page-subtitle").textContent = tr(`sub_${state.page}`);
}

function goPage(page) {
  state.page = page;
  document.querySelectorAll(".nav-item").forEach((b) => b.classList.toggle("active", b.dataset.page === page));
  document.querySelectorAll(".page").forEach((p) => p.classList.toggle("active", p.id === `page-${page}`));
  updatePageHeader();
  if (page === "mods") loadMods();
  if (page === "saves") loadBackups();
  if (page === "system") { loadRuntimes(); loadCache(); }
  if (page === "logs") loadLogsList();
}

document.querySelectorAll(".nav-item").forEach((btn) => {
  btn.onclick = () => goPage(btn.dataset.page);
});
$("btn-goto-settings").onclick = () => goPage("settings");
$("btn-goto-logs").onclick = () => goPage("logs");

document.querySelectorAll(".subtab").forEach((btn) => {
  btn.onclick = () => {
    state.stab = btn.dataset.stab;
    document.querySelectorAll(".subtab").forEach((b) => b.classList.toggle("active", b === btn));
    document.querySelectorAll(".subpage").forEach((p) => p.classList.toggle("active", p.id === `stab-${state.stab}`));
    applySettingsSearch();
  };
});

function applySettingsSearch() {
  const q = ($("settings-search").value || "").trim().toLowerCase();
  const subpages = document.querySelectorAll(".subpage");
  if (!q) {
    subpages.forEach((p) => {
      p.classList.toggle("active", p.id === `stab-${state.stab}`);
      p.querySelectorAll(".row, .panel").forEach((el) => { el.hidden = false; });
    });
    return;
  }
  // Search across all subtabs simultaneously just like VODKA!
  subpages.forEach((p) => {
    let anyInPage = false;
    p.querySelectorAll(".panel").forEach((panel) => {
      let anyInPanel = false;
      panel.querySelectorAll(".row").forEach((row) => {
        const hay = ((row.dataset.search || "") + " " + row.textContent).toLowerCase();
        const hit = hay.includes(q);
        row.hidden = !hit;
        if (hit) anyInPanel = true;
      });
      panel.hidden = !anyInPanel;
      if (anyInPanel) anyInPage = true;
    });
    p.classList.toggle("active", anyInPage);
  });
}
$("settings-search").addEventListener("input", applySettingsSearch);

// ------------------------------------------------------------ Settings Sync
let saveTimer = 0;
function saveLauncherSoon() {
  renderAllSettings();
  setSync("saving");
  clearTimeout(saveTimer);
  saveTimer = setTimeout(async () => {
    try {
      state.settings = await invoke("save_settings", { settings: state.settings });
      setSync("saved");
      renderAllSettings();
    } catch (e) {
      setSync("saved");
      toast(String(e), true);
    }
  }, 200);
}

async function writeIniKey(key, value) {
  state.title[key] = value;
  renderVramFit();
  setSync("saving");
  try {
    state.title = await invoke("set_title_setting", { key, value });
    setSync("saved");
    renderAllSettings();
  } catch (e) {
    setSync("saved");
    toast(String(e), true);
  }
}

function renderAllSettings() {
  const s = state.settings;
  const ini = state.title || {};
  if (!s) return;

  applyTheme(s.theme);
  applyLanguage();

  document.querySelectorAll(".preset-card").forEach((card) => {
    card.classList.toggle("selected", card.dataset.preset === s.preset);
  });

  document.querySelectorAll("[data-lkey]").forEach((group) => {
    const k = group.dataset.lkey;
    group.querySelectorAll("[data-val]").forEach((b) => {
      b.classList.toggle("selected", b.dataset.val === String(s[k]));
    });
  });

  // Sync mirrored Play & Settings selects
  $("q-res").value = s.resolution;
  $("s-res").value = s.resolution;
  $("q-up").value = s.upscaler;
  $("s-up").value = s.upscaler;
  $("q-mode").value = s.upscaler_mode;
  $("s-mode").value = s.upscaler_mode;
  $("q-mode").disabled = s.upscaler === "off";
  $("s-mode").disabled = s.upscaler === "off";
  $("q-fgen").value = s.frame_generator;
  $("s-fgen").value = s.frame_generator;
  $("q-fgen").disabled = s.frame_gen === "off";
  $("s-fgen").disabled = s.frame_gen === "off";

  $("s-dlss-int8").value = s.dlss_int8;
  $("s-dlss-preset").value = s.dlss_preset;
  $("s-crowd").value = s.crowd_density;
  $("s-traffic").value = s.traffic_density;
  $("s-fw").checked = !!s.frame_warp;
  $("fx-overlay").value = s.perf_overlay;
  $("fx-rain").checked = !!s.rain_fix;
  $("l-boost").checked = !!s.engine_boost;
  $("l-prio").checked = !!s.high_priority;
  $("l-skipclean").checked = !!s.skip_cleanup;
  $("l-prompts").value = s.prompts;
  $("l-dstrig").checked = !!s.ds_triggers;
  $("l-dsspk").checked = !!s.ds_speaker;
  $("l-grace").checked = !!s.pipeline_grace;
  $("l-resprio").checked = !!s.residency_priority;
  $("l-ramtrim").checked = !!s.ram_trim;
  $("l-audioms").value = s.audio_device_ms || "40";
  $("l-close").checked = !!s.close_on_launch;

  // Disable NVIDIA-only options cleanly on AMD/Intel GPUs
  const nonNvidia = state.hw && state.hw.gpu_vendor !== "nvidia";
  ["q-up", "s-up"].forEach((id) => {
    const opt = $(id).querySelector('option[value="dlss"]');
    if (opt) opt.disabled = !!nonNvidia;
  });
  $("s-dlss-int8").disabled = !!nonNvidia || s.upscaler !== "dlss";
  $("s-dlss-preset").disabled = !!nonNvidia || s.upscaler !== "dlss" || s.dlss_int8 !== "off";
  $("s-fw").disabled = !!nonNvidia;

  // Bind settings.ini controls
  document.querySelectorAll("[data-ini-key]").forEach((sel) => {
    const k = sel.dataset.iniKey;
    const val = ini[k];
    if (val !== undefined && Array.from(sel.options).some((o) => o.value === val)) {
      sel.value = val;
    } else if (Array.from(sel.options).some((o) => o.value === "default")) {
      sel.value = "default";
    }
  });

  const sharp = parseFloat(ini.upscaler_sharpening);
  const sharpVal = isFinite(sharp) ? sharp : 0.5;
  $("s-sharp").value = String(sharpVal);
  $("s-sharp-val").textContent = sharpVal.toFixed(2);

  // Actionbar summary
  const upText = s.upscaler === "off" ? "Native TAA" : `${s.upscaler.toUpperCase()} ${s.upscaler_mode}`;
  const fgText = s.frame_gen === "off" ? "FG Off" : `${s.frame_generator.toUpperCase()} FG ${s.frame_gen}`;
  $("ab-profile").textContent = `${s.resolution} · ${upText} · ${fgText} · ${s.frame_rate} FPS`;

  renderVramFit();
}

// Wire launcher controls
document.querySelectorAll("[data-lkey]").forEach((group) => {
  const k = group.dataset.lkey;
  group.querySelectorAll("[data-val]").forEach((btn) => {
    btn.onclick = () => {
      if (btn.disabled) return;
      state.settings[k] = btn.dataset.val;
      state.lastTrimUndo = null;
      saveLauncherSoon();
    };
  });
});

function bindLauncherSelect(id, key) {
  $(id).onchange = (e) => {
    state.settings[key] = e.target.value;
    state.lastTrimUndo = null;
    saveLauncherSoon();
  };
}
bindLauncherSelect("q-res", "resolution");
bindLauncherSelect("s-res", "resolution");
bindLauncherSelect("q-up", "upscaler");
bindLauncherSelect("s-up", "upscaler");
bindLauncherSelect("q-mode", "upscaler_mode");
bindLauncherSelect("s-mode", "upscaler_mode");
bindLauncherSelect("q-fgen", "frame_generator");
bindLauncherSelect("s-fgen", "frame_generator");
bindLauncherSelect("s-dlss-int8", "dlss_int8");
bindLauncherSelect("s-dlss-preset", "dlss_preset");
bindLauncherSelect("s-crowd", "crowd_density");
bindLauncherSelect("s-traffic", "traffic_density");
bindLauncherSelect("fx-overlay", "perf_overlay");
bindLauncherSelect("l-prompts", "prompts");
bindLauncherSelect("l-audioms", "audio_device_ms");

function bindLauncherCheck(id, key) {
  $(id).onchange = (e) => {
    state.settings[key] = e.target.checked;
    state.lastTrimUndo = null;
    saveLauncherSoon();
  };
}
bindLauncherCheck("s-fw", "frame_warp");
bindLauncherCheck("fx-rain", "rain_fix");
bindLauncherCheck("l-boost", "engine_boost");
bindLauncherCheck("l-prio", "high_priority");
bindLauncherCheck("l-skipclean", "skip_cleanup");
bindLauncherCheck("l-dstrig", "ds_triggers");
bindLauncherCheck("l-dsspk", "ds_speaker");
bindLauncherCheck("l-grace", "pipeline_grace");
bindLauncherCheck("l-resprio", "residency_priority");
bindLauncherCheck("l-ramtrim", "ram_trim");
bindLauncherCheck("l-close", "close_on_launch");

// Wire settings.ini selects and sliders
document.querySelectorAll("[data-ini-key]").forEach((sel) => {
  sel.onchange = (e) => {
    state.lastTrimUndo = null;
    writeIniKey(sel.dataset.iniKey, e.target.value);
  };
});

$("s-sharp").oninput = (e) => {
  $("s-sharp-val").textContent = parseFloat(e.target.value).toFixed(2);
};
$("s-sharp").onchange = (e) => {
  writeIniKey("upscaler_sharpening", parseFloat(e.target.value).toFixed(2));
};

// Wire preset cards (immediate write to settings.ini + launcher-settings.json)
document.querySelectorAll(".preset-card").forEach((card) => {
  card.onclick = async () => {
    const preset = card.dataset.preset;
    const defaults = PRESET_LAUNCH_DEFAULTS[preset] || {};
    Object.assign(state.settings, defaults, { preset });
    state.lastTrimUndo = null;
    try {
      setSync("saving");
      const res = await invoke("apply_preset_now", { preset, settings: state.settings });
      state.settings = res.settings;
      state.title = res.title_settings;
      setSync("saved");
      renderAllSettings();
      toast(`Applied preset: ${card.querySelector("strong").textContent}`);
    } catch (e) {
      setSync("saved");
      toast(String(e), true);
    }
  };
});

$("btn-reapply-preset").onclick = async () => {
  if (!(await confirmBox("Reset quality overrides?", "Rewrites settings.ini using your currently selected preset template. A backup (settings.ini.launcher-bak) is kept.", "Reset"))) return;
  try {
    const res = await invoke("apply_preset_now", { preset: state.settings.preset, settings: state.settings });
    state.settings = res.settings;
    state.title = res.title_settings;
    renderAllSettings();
    toast("Settings reset to active preset.");
  } catch (e) {
    toast(String(e), true);
  }
};

// Theme & Language controls
document.querySelectorAll("[data-theme-pick]").forEach((btn) => {
  btn.onclick = () => {
    state.settings.theme = btn.dataset.themePick;
    saveLauncherSoon();
  };
});
$("btn-theme-cycle").onclick = () => {
  const idx = THEMES.indexOf(state.settings.theme);
  state.settings.theme = THEMES[(idx + 1) % THEMES.length];
  saveLauncherSoon();
};
$("btn-lang").onclick = () => {
  state.settings.lang = state.settings.lang === "id" ? "en" : "id";
  saveLauncherSoon();
};

// Window buttons
$("win-min").onclick = () => appWindow.minimize();
$("win-max").onclick = () => appWindow.toggleMaximize();
$("win-close").onclick = () => appWindow.close();

// ------------------------------------------------------------ Hardware, Cache, Session
function renderHardware(firstRun) {
  const hw = state.hw;
  if (!hw) return;

  const shortGpu = hw.gpu.replace(/^NVIDIA GeForce /i, "").replace(/ Laptop GPU/i, " Laptop");
  $("rail-gpu").textContent = `${shortGpu} · ${hw.vram_gb} GB`;
  $("fact-gpu").textContent = shortGpu;
  $("fact-gpu").title = hw.gpu;
  $("fact-gpu-sub").textContent = `${hw.gpu_arch.toUpperCase()} · ${hw.vram_gb} GB (~${hw.usable_vram_gb} GB usable)`;
  $("fact-gpu-sub").className = "fact-s " + (hw.vram_gb >= 6 ? "ok" : "warn");
  $("play-fit-arch").textContent = `${shortGpu} (${hw.gpu_arch})`;

  $("hw-cpu").textContent = hw.cpu;
  $("hw-cpu-s").textContent = `${hw.cpu_threads} logical threads`;
  $("hw-gpu").textContent = hw.gpu;
  $("hw-gpu-s").textContent = `${hw.gpu_vendor.toUpperCase()} ${hw.gpu_arch} · ${hw.vram_gb} GB physical / ~${hw.usable_vram_gb} GB usable`;
  $("hw-ram").textContent = `${hw.ram_gb} GB RAM`;
  $("hw-ram-s").textContent = `${hw.free_ram_gb} GB currently free`;
  $("hw-os").textContent = hw.os;
  $("hw-os-s").textContent = "Windows x64";

  $("rec-reason").textContent = hw.reason;
  document.querySelectorAll("[data-rec-badge]").forEach((b) => {
    b.hidden = b.dataset.recBadge !== hw.recommended;
  });

  if (firstRun) {
    state.settings.preset = hw.recommended;
    Object.assign(state.settings, PRESET_LAUNCH_DEFAULTS[hw.recommended] || {});
    if (hw.gpu_vendor !== "nvidia") {
      state.settings.upscaler = hw.gpu_vendor === "intel" ? "xess" : "fsr";
      state.settings.dlss_int8 = "off";
      state.settings.frame_warp = false;
    } else if (hw.gpu_arch === "ada" || hw.gpu_arch === "blackwell") {
      state.settings.dlss_int8 = "off";
    }
    saveLauncherSoon();
  } else if (hw.gpu_vendor !== "nvidia" && state.settings.upscaler === "dlss") {
    state.settings.upscaler = hw.gpu_vendor === "intel" ? "xess" : "fsr";
    state.settings.frame_warp = false;
    saveLauncherSoon();
  }
  renderAllSettings();
}

function updateReadiness() {
  const dot = $("rail-dot");
  const txt = $("rail-status-text");
  const banner = $("play-setup-banner");
  dot.classList.remove("warn", "danger");

  if (!state.engineOk) {
    dot.classList.add("danger");
    txt.textContent = "Engine missing";
    banner.hidden = false;
    $("play-banner-title").textContent = "SeFruitProject.exe not found";
    $("play-banner-text").textContent = "Place SeFruitLauncher.exe inside your SeFruitProject install folder.";
    $("play-banner-btn").textContent = "Open folder";
    $("play-banner-btn").onclick = () => invoke("open_folder", { which: "root" });
  } else if (!state.gameDir) {
    dot.classList.add("warn");
    txt.textContent = "Set game folder";
    banner.hidden = false;
    $("play-banner-title").textContent = "Game folder not configured";
    $("play-banner-text").textContent = "Choose the folder containing game_scarlett_master.exe before launching.";
    $("play-banner-btn").textContent = "Choose folder";
    $("play-banner-btn").onclick = pickGameDir;
  } else {
    txt.textContent = state.running ? "Game running" : "Ready to play";
    banner.hidden = true;
  }

  $("sys-game-path").textContent = state.gameDir || "Not set";
  $("sys-root-path").textContent = state.root;
}

async function loadCache() {
  try {
    const c = await invoke("get_cache_status");
    state.cache = c;
    $("fact-cache").textContent = c.warm ? `Warm (${c.pipelines.toLocaleString()})` : `Cold (${c.pipelines.toLocaleString()})`;
    $("fact-cache-sub").textContent = c.warm ? `Fast Boot ON · ${c.size_mb} MB` : "First launch compiles shaders";
    $("fact-cache-sub").className = "fact-s " + (c.warm ? "ok" : "warn");
    $("sys-cache-label").textContent = `${c.pipelines.toLocaleString()} pipeline blobs · ${c.shaders.toLocaleString()} shaders (${c.size_mb} MB)`;
  } catch (e) {
    $("fact-cache").textContent = "Unavailable";
  }
}

async function loadLastSession() {
  const box = $("last-session-box");
  try {
    const ls = await invoke("get_last_session");
    if (!ls) {
      box.innerHTML = '<div class="empty-inline">No recorded sessions yet. Launch the game to collect telemetry.</div>';
      return;
    }
    const clean = ls.exit.startsWith("0 ");
    box.innerHTML = `
      <div class="kv"><span>Played</span><b>${fmtStamp(ls.stamp)}</b></div>
      <div class="kv"><span>Duration</span><b>${fmtDuration(ls.duration_s)}</b></div>
      <div class="kv"><span>Peak VRAM</span><b>${ls.peak_vram === "-" ? "-" : Number(ls.peak_vram).toLocaleString() + " MiB"}</b></div>
      <div class="kv"><span>Min Free VRAM</span><b>${ls.min_free_vram === "-" ? "-" : Number(ls.min_free_vram).toLocaleString() + " MiB"}</b></div>
      <div class="kv"><span>Peak GPU Temp</span><b>${ls.peak_temp === "-" ? "-" : ls.peak_temp + " C"}</b></div>
      <div class="kv"><span>Exit Status</span><b class="${clean ? "ok" : "warn"}">${clean ? "Clean (0)" : ls.exit}</b></div>
    `;
  } catch (e) {
    box.innerHTML = '<div class="empty-inline">Could not read session telemetry.</div>';
  }
}

// ------------------------------------------------------------ Mods Manager
async function loadMods() {
  const listEl = $("mods-list");
  try {
    const mods = await invoke("list_mods");
    state.mods = mods;
    renderMods();
  } catch (e) {
    listEl.innerHTML = `<div class="empty-state">Error reading mods: ${String(e)}</div>`;
  }
}

function renderMods() {
  const mods = state.mods || [];
  const active = mods.filter((m) => m.enabled).length;
  $("nav-mods-count").textContent = String(active);
  $("fact-mods").textContent = `${active} / ${mods.length}`;
  $("fact-mods-sub").textContent = mods.length ? "DLL & ASI in mods/" : "No mods installed";
  $("mods-summary").textContent = `${active} enabled · ${mods.length - active} disabled · ${mods.length} total`;

  const listEl = $("mods-list");
  listEl.innerHTML = "";
  if (!mods.length) {
    listEl.innerHTML = '<div class="empty-state">No .dll or .asi mods found in mods/. Click Add mod to install one.</div>';
    return;
  }

  for (const m of mods) {
    const row = document.createElement("div");
    row.className = "item-row";
    const sizeLabel = m.size_kb >= 1024 ? `${(m.size_kb / 1024).toFixed(1)} MB` : `${m.size_kb} KB`;
    row.innerHTML = `
      <div class="item-main">
        <div class="item-title">
          <span></span>
          <span class="badge">${m.kind}</span>
          ${m.is_core ? '<span class="badge ok">Core</span>' : ""}
          ${!m.enabled ? '<span class="badge warn">Disabled</span>' : ""}
        </div>
        <div class="item-sub">${m.file_name} · ${sizeLabel}</div>
      </div>
      <div class="toolbar-actions">
        <label class="toggle" title="Enable or disable mod"><input type="checkbox" ${m.enabled ? "checked" : ""} ${state.running ? "disabled" : ""}><span></span></label>
        <button type="button" class="btn sm danger" title="Delete mod" ${state.running ? "disabled" : ""}><svg><use href="#i-trash"/></svg></button>
      </div>`;
    row.querySelector(".item-title span").textContent = m.name;

    row.querySelector('input[type="checkbox"]').onchange = async (e) => {
      try {
        state.mods = await invoke("toggle_mod", { fileName: m.file_name, enabled: e.target.checked });
        renderMods();
        toast(`${m.name} ${e.target.checked ? "enabled" : "disabled"}.`);
      } catch (err) {
        e.target.checked = !e.target.checked;
        toast(String(err), true);
      }
    };

    row.querySelector(".danger").onclick = async () => {
      if (!(await confirmBox("Delete mod?", `Remove ${m.file_name} from mods/? This cannot be undone.`, "Delete"))) return;
      try {
        state.mods = await invoke("delete_mod", { fileName: m.file_name });
        renderMods();
        toast(`Deleted ${m.file_name}.`);
      } catch (err) {
        toast(String(err), true);
      }
    };
    listEl.appendChild(row);
  }
}

$("mods-refresh").onclick = loadMods;
$("mods-open").onclick = () => invoke("open_folder", { which: "mods" });
$("mods-add").onclick = async () => {
  try {
    const next = await invoke("add_mod");
    if (next) {
      state.mods = next;
      renderMods();
      toast("Mod installed into mods/.");
    }
  } catch (e) {
    toast(String(e), true);
  }
};

// ------------------------------------------------------------ Runtimes & System
async function loadRuntimes() {
  const listEl = $("rt-list");
  try {
    const rt = await invoke("get_runtimes_status");
    state.runtimes = rt;
    const isNvidia = !state.hw || state.hw.gpu_vendor === "nvidia";
    const required = rt.packages.filter((p) => !p.optional && (p.required_for === "all" || (isNvidia && p.required_for === "nvidia")));
    const missingReq = required.filter((p) => !p.installed);

    $("fact-runtimes").textContent = `${required.length - missingReq.length} / ${required.length} ready`;
    $("fact-runtimes-sub").textContent = missingReq.length ? `Missing: ${missingReq.map((p) => p.id).join(", ")}` : (rt.nvprofile_applied ? "Verified · NVProfile OK" : "All required verified");
    $("fact-runtimes-sub").className = "fact-s " + (missingReq.length ? "warn" : "ok");
    $("nav-sys-dot").hidden = missingReq.length === 0;
    $("rt-install-missing").disabled = missingReq.length === 0 || !rt.script_ok;
    $("rt-nvprofile").textContent = rt.nvprofile_applied ? "Re-apply NVProfile" : "Apply NVProfile";

    listEl.innerHTML = "";
    for (const p of rt.packages) {
      const row = document.createElement("div");
      row.className = "item-row";
      row.innerHTML = `
        <div class="item-main">
          <div class="item-title">
            <span>${p.label}</span>
            <span class="badge ${p.installed ? "ok" : (p.optional ? "" : "warn")}">${p.installed ? "Installed" : (p.optional ? "Optional" : "Missing")}</span>
          </div>
          <div class="item-sub">${p.detail}</div>
        </div>
        <div class="toolbar-actions">
          <button type="button" class="btn sm ghost" ${!rt.script_ok ? "disabled" : ""}>${p.installed ? "Reinstall" : "Install"}</button>
        </div>`;
      row.querySelector("button").onclick = () => runRuntimeInstall([p.id]);
      listEl.appendChild(row);
    }
  } catch (e) {
    listEl.innerHTML = `<div class="empty-state">Error checking runtimes: ${String(e)}</div>`;
  }
}

async function runRuntimeInstall(components) {
  toast(`Installing runtimes (${components.join(", ")})... check the console window.`);
  try {
    state.runtimes = await invoke("install_runtimes", { components });
    await loadRuntimes();
    toast("Runtime installation finished.");
  } catch (e) {
    toast(String(e), true);
    await loadRuntimes();
  }
}

$("rt-install-missing").onclick = () => {
  if (!state.runtimes) return;
  const isNvidia = !state.hw || state.hw.gpu_vendor === "nvidia";
  const missing = state.runtimes.packages
    .filter((p) => !p.optional && !p.installed && (p.required_for === "all" || (isNvidia && p.required_for === "nvidia")))
    .map((p) => p.id);
  if (missing.length) runRuntimeInstall(missing);
};

$("rt-nvprofile").onclick = async () => {
  const btn = $("rt-nvprofile");
  btn.disabled = true;
  try {
    const msg = await invoke("apply_nvprofile");
    toast(msg);
    loadRuntimes();
  } catch (e) {
    toast(String(e), true);
  } finally {
    btn.disabled = false;
  }
};

async function pickGameDir() {
  try {
    const dir = await invoke("pick_game_dir");
    if (dir) {
      state.gameDir = dir;
      updateReadiness();
      toast("Game folder saved.");
      return true;
    }
  } catch (e) {
    toast(String(e), true);
  }
  return false;
}
$("sys-pick-game").onclick = pickGameDir;
$("sys-open-game").onclick = () => invoke("open_folder", { which: "game" }).catch((e) => toast(String(e), true));
$("sys-open-root").onclick = () => invoke("open_folder", { which: "root" });
$("sys-open-data").onclick = () => invoke("open_folder", { which: "data" });
$("sys-open-cache").onclick = () => invoke("open_folder", { which: "cache" });
$("sys-cache-refresh").onclick = loadCache;
$("sys-cache-clear").onclick = async () => {
  if (!(await confirmBox("Clear shader & pipeline cache?", "Your next launch will recompile all shaders from scratch (Cold Start, several minutes). Only do this if graphics are corrupted.", "Clear cache"))) return;
  try {
    await invoke("clear_shader_cache");
    await loadCache();
    toast("Shader cache cleared.");
  } catch (e) {
    toast(String(e), true);
  }
};

async function copyText(text) {
  try {
    await navigator.clipboard.writeText(text);
  } catch {
    const ta = document.createElement("textarea");
    ta.value = text;
    document.body.appendChild(ta);
    ta.select();
    document.execCommand("copy");
    ta.remove();
  }
}

$("btn-copy-diag").onclick = async () => {
  try {
    const diag = await invoke("build_diagnostics");
    await copyText(diag);
    toast("Diagnostics copied to clipboard.");
  } catch (e) {
    toast(String(e), true);
  }
};

// ------------------------------------------------------------ Saves / Backups
async function loadBackups() {
  const box = $("bk-list");
  try {
    const list = await invoke("list_backups");
    box.innerHTML = "";
    if (!list.length) {
      box.innerHTML = '<div class="empty-state">No backups yet. Click Create backup before changing mods or presets.</div>';
      return;
    }
    for (const b of list) {
      const row = document.createElement("div");
      row.className = "item-row";
      const stampPart = b.name.slice(-15);
      const isDate = /^\d{8}-\d{6}$/.test(stampPart);
      const title = isDate ? fmtStamp(stampPart) : b.name;
      const kind = !b.restorable
        ? "Rollback archive (read-only)"
        : b.name.startsWith("pre-restore")
        ? "Auto pre-restore backup"
        : "Manual save backup";
      row.innerHTML = `
        <div class="item-main">
          <div class="item-title">
            <span></span>
            ${b.has_saves ? '<span class="badge ok">Saves</span>' : ""}
            ${!b.restorable ? '<span class="badge">Rollback</span>' : ""}
          </div>
          <div class="item-sub">${kind} · ${b.name} · ${b.size_mb} MB</div>
        </div>
        <div class="toolbar-actions">
          ${b.restorable ? '<button type="button" class="btn sm ghost" data-act="restore"><svg><use href="#i-restore"/></svg>Restore</button>' : ""}
          <button type="button" class="btn sm danger" data-act="delete" title="Delete"><svg><use href="#i-trash"/></svg></button>
        </div>`;
      row.querySelector(".item-title span").textContent = title;
      const restoreBtn = row.querySelector('[data-act="restore"]');
      if (restoreBtn) {
        restoreBtn.onclick = async () => {
          if (!(await confirmBox("Restore backup?", `Replace current saves and settings with ${title}?\nA pre-restore safety backup is created first.`, "Restore"))) return;
          try {
            await invoke("restore_backup", { name: b.name });
            const st = await invoke("get_state");
            state.settings = st.settings;
            state.title = st.title_settings;
            renderAllSettings();
            toast("Backup restored.");
            loadBackups();
          } catch (e) { toast(String(e), true); }
        };
      }
      row.querySelector('[data-act="delete"]').onclick = async () => {
        if (!(await confirmBox("Delete backup?", `Permanently delete ${b.name}?`, "Delete"))) return;
        try {
          await invoke("delete_backup", { name: b.name });
          loadBackups();
          toast("Backup deleted.");
        } catch (e) { toast(String(e), true); }
      };
      box.appendChild(row);
    }
  } catch (e) {
    box.innerHTML = `<div class="empty-state">Error listing backups: ${String(e)}</div>`;
  }
}

$("bk-create").onclick = async () => {
  const btn = $("bk-create");
  btn.disabled = true;
  try {
    await invoke("create_backup");
    toast("Backup created.");
    loadBackups();
  } catch (e) {
    toast(String(e), true);
  } finally {
    btn.disabled = false;
  }
};
$("bk-open").onclick = () => invoke("open_folder", { which: "backups" });

// ------------------------------------------------------------ Logs Viewer
async function loadLogsList() {
  const sel = $("log-select");
  try {
    const logs = await invoke("list_logs");
    const prev = sel.value;
    sel.innerHTML = "";
    if (!logs.length) {
      sel.innerHTML = '<option value="">No logs found</option>';
      $("log-view").textContent = "No session logs found yet. Launch the game to generate logs/play.log.";
      return;
    }
    for (const l of logs) {
      const opt = document.createElement("option");
      opt.value = l.id;
      opt.textContent = `${l.label} (${l.size_kb} KB)`;
      sel.appendChild(opt);
    }
    if (prev && logs.some((l) => l.id === prev)) sel.value = prev;
    await loadSelectedLog();
  } catch (e) {
    $("log-view").textContent = `Error listing logs: ${String(e)}`;
  }
}

async function loadSelectedLog() {
  const id = $("log-select").value;
  if (!id) return;
  $("log-view").textContent = "Loading log...";
  try {
    state.rawLog = await invoke("read_log", { id, maxLines: 800 });
    renderFilteredLog();
  } catch (e) {
    $("log-view").textContent = `Could not read log: ${String(e)}`;
  }
}

function renderFilteredLog() {
  const q = ($("log-search").value || "").trim().toLowerCase();
  const flt = state.logFilter;
  const lines = (state.rawLog || "").split("\n").filter((line) => {
    const low = line.toLowerCase();
    if (flt === "warn" && !/(warn|error|panic|fail|crash|exception|oom)/.test(low)) return false;
    if (flt === "perf" && !/(vram|fps|card_mb|copies|xess|dlss|budget|frame|heap|trim|guard)/.test(low)) return false;
    if (q && !low.includes(q)) return false;
    return true;
  });
  const view = $("log-view");
  view.textContent = lines.length ? lines.join("\n") : "No lines match the current filter.";
  view.parentElement.scrollTop = view.parentElement.scrollHeight;
}

$("log-select").onchange = loadSelectedLog;
$("log-refresh").onclick = loadSelectedLog;
$("log-search").oninput = renderFilteredLog;
$("log-open").onclick = () => invoke("open_folder", { which: "logs" });
$("log-copy").onclick = async () => {
  await copyText($("log-view").textContent || "");
  toast("Visible log copied to clipboard.");
};
$("log-filter-seg").querySelectorAll("button").forEach((b) => {
  b.onclick = () => {
    state.logFilter = b.dataset.lflt;
    $("log-filter-seg").querySelectorAll("button").forEach((x) => x.classList.toggle("active", x === b));
    renderFilteredLog();
  };
});

// ------------------------------------------------------------ Launch & Stop
function updateRunningUi() {
  const btn = $("launch-btn");
  const mirror = $("ab-play-mirror");
  const label = state.running ? tr("running_game") : tr("launch_game");
  btn.classList.toggle("running", state.running);
  $("launch-text").textContent = label;
  mirror.disabled = state.running;
  $("ab-play-text").textContent = label;
  $("stop-btn").hidden = !state.running;
  updateReadiness();
}

let pollTimer = 0;
function pollGame() {
  clearInterval(pollTimer);
  pollTimer = setInterval(async () => {
    const r = await invoke("game_running");
    if (r !== state.running) {
      state.running = r;
      updateRunningUi();
      if (!r) {
        clearInterval(pollTimer);
        loadLastSession();
        loadCache();
        if (state.page === "mods") renderMods();
      }
    }
  }, 2000);
}

async function triggerLaunch() {
  if (state.running) return;
  if (!state.gameDir && !(await pickGameDir())) {
    toast("Choose your game folder first (containing game_scarlett_master.exe).", true);
    return;
  }
  const btn = $("launch-btn");
  btn.disabled = true;
  $("ab-play-mirror").disabled = true;
  try {
    clearTimeout(saveTimer);
    await invoke("launch", { settings: state.settings });
    state.settings.applied_preset = state.settings.preset;
    state.running = true;
    updateRunningUi();
    toast("Launching SeFruitProject... watch the console window for progress.");
    pollGame();
  } catch (e) {
    toast(String(e), true);
  } finally {
    btn.disabled = false;
    $("ab-play-mirror").disabled = state.running;
  }
}
$("launch-btn").onclick = triggerLaunch;
$("ab-play-mirror").onclick = triggerLaunch;

$("stop-btn").onclick = async () => {
  if (!(await confirmBox("Stop game?", "Force-close SeFruitProject.exe now? Unsaved progress will be lost.", "Stop game"))) return;
  try {
    await invoke("stop_game");
    state.running = false;
    updateRunningUi();
    toast("Game stopped.");
    loadLastSession();
  } catch (e) {
    toast(String(e), true);
  }
};

// ------------------------------------------------------------ Boot
document.addEventListener("contextmenu", (e) => {
  if (!e.target.closest(".log-box, input, .mono-path")) e.preventDefault();
});

(async function init() {
  const st = await invoke("get_state");
  state.root = st.root;
  state.version = st.version;
  state.engineOk = st.engine_ok;
  state.gameDir = st.game_dir;
  state.settings = st.settings;
  state.title = st.title_settings || {};

  $("rail-ver").textContent = `Launcher v${st.version}`;
  renderAllSettings();
  updateReadiness();

  state.running = await invoke("game_running");
  updateRunningUi();
  if (state.running) pollGame();

  invoke("get_hardware").then((hw) => {
    state.hw = hw;
    renderHardware(!st.settings_saved);
    loadRuntimes();
  });
  loadCache();
  loadLastSession();
  loadMods();
})().catch((e) => toast(String(e), true));
