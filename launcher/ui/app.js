"use strict";

const T = window.__TAURI__;
const invoke = T.core.invoke;
const appWindow = T.window.getCurrentWindow();
const $ = (id) => document.getElementById(id);

const PRESET_NAMES = { low: "LOW VRAM", balanced: "BALANCED", high: "HIGH QUALITY" };
const PRESET_DEFAULTS = {
  low: { resolution: "1280x720", upscaler_mode: "performance" },
  balanced: { resolution: "1664x936", upscaler_mode: "performance" },
  high: { resolution: "1920x1080", upscaler_mode: "quality" },
};

let settings = null;
let hardware = null;
let gameDir = null;
let running = false;

// ------------------------------------------------------------ helpers
let toastTimer = 0;
function toast(msg, isErr = false) {
  const t = $("toast");
  t.textContent = msg;
  t.classList.toggle("err", isErr);
  t.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => t.classList.remove("show"), isErr ? 6000 : 3000);
}

function confirmBox(title, text, yesLabel = "Confirm") {
  return new Promise((resolve) => {
    $("modal-title").textContent = title;
    $("modal-text").textContent = text;
    $("modal-yes").textContent = yesLabel;
    $("modal").classList.add("show");
    const done = (v) => {
      $("modal").classList.remove("show");
      $("modal-yes").onclick = $("modal-no").onclick = null;
      resolve(v);
    };
    $("modal-yes").onclick = () => done(true);
    $("modal-no").onclick = () => done(false);
  });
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

// ------------------------------------------------------------ window controls
$("win-min").onclick = () => appWindow.minimize();
$("win-max").onclick = () => appWindow.toggleMaximize();
$("win-close").onclick = () => appWindow.close();

// ------------------------------------------------------------ navigation
document.querySelectorAll(".nav-item").forEach((btn) => {
  btn.onclick = () => {
    document.querySelectorAll(".nav-item").forEach((b) => b.classList.toggle("active", b === btn));
    document.querySelectorAll(".page").forEach((p) => p.classList.toggle("active", p.id === `page-${btn.dataset.page}`));
    if (btn.dataset.page === "backup") loadBackups();
  };
});

// ------------------------------------------------------------ settings UI
function renderSettings() {
  document.querySelectorAll("[data-group]").forEach((group) => {
    const key = group.dataset.group;
    group.querySelectorAll("[data-value]").forEach((b) => b.classList.toggle("selected", b.dataset.value === settings[key]));
  });
  $("sel-upscaler").value = settings.upscaler;
  $("sel-mode").value = settings.upscaler_mode;
  $("sel-mode").disabled = settings.upscaler === "off";
  $("sel-crowd").value = settings.crowd_density;
  $("sel-traffic").value = settings.traffic_density;
  $("set-boost").checked = !!settings.engine_boost;
  $("set-priority").checked = !!settings.high_priority;
  $("set-framewarp").checked = !!settings.frame_warp;
  $("set-dstriggers").checked = !!settings.ds_triggers;
  $("set-close").checked = !!settings.close_on_launch;

  let hint = "";
  if (settings.frame_gen === "2x" && settings.upscaler === "off") hint = "Frame generation works best with an upscaler on.";
  else if (settings.frame_warp && settings.frame_gen === "2x") hint = "Reflex 2 Frame Warp works best with Frame Gen off (experimental with 2x).";
  else if (settings.preset === "high" && hardware && hardware.vram_gb > 0 && hardware.vram_gb < 8) hint = "High Quality may run out of VRAM on this GPU.";
  else if (settings.preset !== settings.applied_preset) hint = `${PRESET_NAMES[settings.preset]} graphics will be written to settings.ini on launch.`;
  $("adv-hint").textContent = hint;
}

let saveTimer = 0;
function saveSoon() {
  renderSettings();
  clearTimeout(saveTimer);
  saveTimer = setTimeout(async () => {
    try {
      settings = await invoke("save_settings", { settings });
      renderSettings();
    } catch (e) {
      toast(String(e), true);
    }
  }, 250);
}

document.querySelectorAll("[data-group]").forEach((group) => {
  const key = group.dataset.group;
  group.querySelectorAll("[data-value]").forEach((b) => {
    b.addEventListener("click", () => {
      if (b.disabled) return;
      settings[key] = b.dataset.value;
      if (key === "preset") Object.assign(settings, PRESET_DEFAULTS[b.dataset.value]);
      saveSoon();
    });
  });
});
$("sel-upscaler").onchange = (e) => { settings.upscaler = e.target.value; saveSoon(); };
$("sel-mode").onchange = (e) => { settings.upscaler_mode = e.target.value; saveSoon(); };
$("sel-crowd").onchange = (e) => { settings.crowd_density = e.target.value; saveSoon(); };
$("sel-traffic").onchange = (e) => { settings.traffic_density = e.target.value; saveSoon(); };
$("set-boost").onchange = (e) => { settings.engine_boost = e.target.checked; saveSoon(); };
$("set-priority").onchange = (e) => { settings.high_priority = e.target.checked; saveSoon(); };
$("set-framewarp").onchange = (e) => { settings.frame_warp = e.target.checked; saveSoon(); };
$("set-dstriggers").onchange = (e) => { settings.ds_triggers = e.target.checked; saveSoon(); };
$("set-close").onchange = (e) => { settings.close_on_launch = e.target.checked; saveSoon(); };

// ------------------------------------------------------------ hardware
function renderHardware(firstRun) {
  const hw = hardware;
  $("hw-cpu").textContent = hw.cpu;
  $("hw-cpu").title = hw.cpu;
  $("hw-cpu-s").textContent = hw.cpu_threads ? `${hw.cpu_threads} threads • Detected` : "Detected";
  $("hw-gpu").textContent = hw.gpu;
  $("hw-gpu").title = hw.gpu;
  $("hw-gpu-s").textContent = hw.vram_gb ? `VRAM ${hw.vram_gb} GB` : "VRAM unknown";
  $("hw-gpu-s").className = "hw-s " + (hw.vram_gb >= 6 ? "ok" : "warn");
  $("hw-ram").textContent = `${hw.ram_gb} GB`;
  $("hw-ram-s").textContent = hw.ram_gb >= 16 ? "OK" : "Low (16 GB+ recommended)";
  $("hw-ram-s").className = "hw-s " + (hw.ram_gb >= 16 ? "ok" : "warn");
  $("hw-os").textContent = hw.os;
  $("hw-os-s").textContent = "Ready";

  $("rec-name").textContent = PRESET_NAMES[hw.recommended];
  $("rec-reason").textContent = hw.reason;
  document.querySelectorAll(".preset").forEach((p) => p.classList.toggle("recommended", p.dataset.value === hw.recommended));

  const dlss = $("sel-upscaler").querySelector('option[value="dlss"]');
  if (hw.gpu_vendor !== "nvidia") {
    dlss.disabled = true;
    dlss.textContent = "DLSS (NVIDIA RTX only)";
    $("set-framewarp").disabled = true;
    if (settings.frame_warp) {
      settings.frame_warp = false;
      saveSoon();
    }
  }

  if (firstRun) {
    settings.preset = hw.recommended;
    Object.assign(settings, PRESET_DEFAULTS[hw.recommended]);
    if (hw.gpu_vendor !== "nvidia") settings.upscaler = hw.gpu_vendor === "intel" ? "xess" : "fsr";
    saveSoon();
  } else if (hw.gpu_vendor !== "nvidia" && settings.upscaler === "dlss") {
    settings.upscaler = "fsr";
    saveSoon();
  }
  renderSettings();
}

// ------------------------------------------------------------ status panel
function renderGameDir() {
  const ok = !!gameDir;
  $("st-game").textContent = ok ? gameDir : "Not set";
  $("st-game").title = gameDir || "";
  $("st-game").className = "path " + (ok ? "" : "warn");
  $("set-game").textContent = ok ? gameDir : "Not set: choose the folder with game_scarlett_master.exe";
  $("set-game").classList.toggle("bad", !ok);
}

function renderPill(engineOk) {
  const pill = $("sys-pill");
  let text = "System detected", warn = false;
  if (!engineOk) { text = "SeFruitProject.exe missing"; warn = true; }
  else if (!gameDir) { text = "Game folder not set"; warn = true; }
  pill.classList.toggle("warn", warn);
  $("sys-pill-text").textContent = text;
}

async function loadCache() {
  const c = await invoke("get_cache_status");
  const pct = Math.min(100, (c.pipelines / 80000) * 100);
  $("st-cache-bar").style.width = `${Math.max(pct, c.pipelines ? 3 : 0)}%`;
  if (c.warm) {
    $("st-cache").textContent = `Warm • ${c.pipelines.toLocaleString()} pipelines`;
    $("st-cache").className = "good";
  } else {
    $("st-cache").textContent = c.pipelines ? `Building • ${c.pipelines.toLocaleString()}` : "Cold (first launch compiles)";
    $("st-cache").className = "warn";
  }
}

async function loadLastSession() {
  const s = await invoke("get_last_session");
  if (!s) return;
  $("ls-when").textContent = fmtStamp(s.stamp);
  $("ls-dur").textContent = fmtDuration(s.duration_s);
  $("ls-vram").textContent = s.peak_vram === "-" ? "-" : `${Number(s.peak_vram).toLocaleString()} MiB`;
  $("ls-temp").textContent = s.peak_temp === "-" ? "-" : `${s.peak_temp} °C`;
  $("ls-exit").textContent = s.exit.startsWith("0 ") ? "Clean (0)" : s.exit;
  $("ls-exit").className = s.exit.startsWith("0 ") ? "good" : "warn";
}

// ------------------------------------------------------------ game folder
async function pickGameDir() {
  try {
    const dir = await invoke("pick_game_dir");
    if (dir) {
      gameDir = dir;
      renderGameDir();
      renderPill(true);
      toast("Game folder saved.");
      return true;
    }
  } catch (e) {
    toast(String(e), true);
  }
  return false;
}
$("set-pick").onclick = pickGameDir;
$("set-open-game").onclick = () => invoke("open_folder", { which: "game" }).catch((e) => toast(String(e), true));
$("set-open-root").onclick = () => invoke("open_folder", { which: "root" });
$("set-open-logs").onclick = () => invoke("open_folder", { which: "logs" });

// ------------------------------------------------------------ launch
function setRunning(v) {
  running = v;
  const btn = $("launch-btn");
  btn.classList.toggle("running", v);
  $("launch-text").textContent = v ? "GAME RUNNING" : "LAUNCH GAME";
}

let pollTimer = 0;
function pollGame() {
  clearInterval(pollTimer);
  pollTimer = setInterval(async () => {
    const r = await invoke("game_running");
    if (!r) {
      clearInterval(pollTimer);
      setRunning(false);
      loadLastSession();
      loadCache();
    }
  }, 2000);
}

$("launch-btn").onclick = async () => {
  if (running) return;
  if (!gameDir && !(await pickGameDir())) {
    toast("Choose your game folder first (the one with game_scarlett_master.exe).", true);
    return;
  }
  const btn = $("launch-btn");
  btn.disabled = true;
  try {
    clearTimeout(saveTimer);
    await invoke("launch", { settings });
    settings.applied_preset = settings.preset;
    renderSettings();
    setRunning(true);
    toast("Starting SeFruitProject… the console window shows progress.");
    pollGame();
  } catch (e) {
    toast(String(e), true);
  } finally {
    btn.disabled = false;
  }
};

// ------------------------------------------------------------ backups
async function loadBackups() {
  const list = await invoke("list_backups");
  const box = $("bk-list");
  box.innerHTML = "";
  if (!list.length) {
    box.innerHTML = '<div class="empty">No backups yet. Create one before trying new mods or presets.</div>';
    return;
  }
  for (const b of list) {
    const row = document.createElement("div");
    row.className = "bk";
    const stampPart = b.name.slice(-15);
    const kind = b.name.startsWith("pre-restore") ? "Automatic (before restore)" : "Manual backup";
    row.innerHTML = `
      <svg><use href="#i-archive"/></svg>
      <div><div class="bk-name"></div><div class="bk-meta"></div></div>
      <div class="bk-size"></div>
      <div class="row-btns">
        <button class="btn" data-act="restore"><svg><use href="#i-restore"/></svg>Restore</button>
        <button class="btn danger" data-act="delete" title="Delete"><svg><use href="#i-trash"/></svg></button>
      </div>`;
    row.querySelector(".bk-name").textContent = fmtStamp(stampPart);
    row.querySelector(".bk-meta").textContent = `${kind}${b.has_saves ? " • saves included" : ""}`;
    row.querySelector(".bk-size").textContent = `${b.size_mb} MB`;
    row.querySelector('[data-act="restore"]').onclick = async () => {
      if (!(await confirmBox("Restore this backup?", `Your current saves and settings will be replaced by the backup from ${fmtStamp(stampPart)}.\nA safety backup is made first.`, "Restore"))) return;
      try {
        await invoke("restore_backup", { name: b.name });
        const st = await invoke("get_state");
        settings = st.settings;
        renderSettings();
        toast("Backup restored.");
        loadBackups();
      } catch (e) { toast(String(e), true); }
    };
    row.querySelector('[data-act="delete"]').onclick = async () => {
      if (!(await confirmBox("Delete this backup?", `The backup from ${fmtStamp(stampPart)} will be removed permanently.`, "Delete"))) return;
      try {
        await invoke("delete_backup", { name: b.name });
        loadBackups();
      } catch (e) { toast(String(e), true); }
    };
    box.appendChild(row);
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

// ------------------------------------------------------------ boot
document.addEventListener("contextmenu", (e) => e.preventDefault());

(async function init() {
  const st = await invoke("get_state");
  settings = st.settings;
  gameDir = st.game_dir;
  $("side-version").textContent = `SeFruitProject Launcher v${st.version}`;
  $("about-ver").textContent = `v${st.version}`;
  $("set-root").textContent = st.root;
  $("st-engine").textContent = st.engine_ok ? "SeFruitProject.exe ready" : "SeFruitProject.exe missing";
  $("st-engine").className = st.engine_ok ? "good" : "warn";
  renderGameDir();
  renderPill(st.engine_ok);
  renderSettings();

  setRunning(await invoke("game_running"));
  if (running) pollGame();

  invoke("get_hardware").then((hw) => { hardware = hw; renderHardware(!st.settings_saved); });
  loadCache();
  loadLastSession();
})().catch((e) => toast(String(e), true));
