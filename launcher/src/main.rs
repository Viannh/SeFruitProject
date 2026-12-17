#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod hw;
mod mods;
mod presets;
mod runtimes;
mod settings_ini;

use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::fs;
use std::os::windows::process::CommandExt;
use std::path::{Path, PathBuf};
use std::process::{Child, Command};
use std::sync::Mutex;
use tauri::State;
use tauri_plugin_dialog::DialogExt;

const GAME_EXE: &str = "game_scarlett_master.exe";
const ENGINE_EXE: &str = "SeFruitProject.exe";
const SETTINGS_FILE: &str = "launcher-settings.json";
const TITLE_ID: &str = "7952987A";
const CREATE_NEW_CONSOLE: u32 = 0x0000_0010;
const CREATE_NO_WINDOW: u32 = 0x0800_0000;

struct Running(Mutex<Option<Child>>);

fn root() -> PathBuf {
    std::env::current_exe()
        .ok()
        .and_then(|p| p.parent().map(Path::to_path_buf))
        .unwrap_or_else(|| PathBuf::from("."))
}

fn title_data() -> PathBuf {
    root().join("data").join(TITLE_ID)
}

fn settings_ini_path() -> PathBuf {
    title_data().join("settings.ini")
}

// ---------------------------------------------------------------- settings

#[derive(Serialize, Deserialize, Clone, Debug)]
#[serde(default)]
pub struct LauncherSettings {
    pub preset: String,
    pub applied_preset: String,
    pub console: String,
    pub resolution: String,
    pub upscaler: String,
    pub upscaler_mode: String,
    pub dlss_int8: String,
    pub dlss_preset: String,
    pub frame_gen: String,
    pub frame_generator: String,
    pub frame_rate: String,
    pub display_mode: String,
    pub crowd_density: String,
    pub traffic_density: String,
    pub engine_boost: bool,
    pub frame_warp: bool,
    pub ds_triggers: bool,
    pub ds_speaker: bool,
    pub high_priority: bool,
    pub rain_fix: bool,
    pub residency_priority: bool,
    pub pipeline_grace: bool,
    pub ram_trim: bool,
    pub audio_device_ms: String,
    pub prompts: String,
    pub perf_overlay: String,
    pub skip_cleanup: bool,
    pub close_on_launch: bool,
    pub theme: String,
    pub lang: String,
}

impl Default for LauncherSettings {
    fn default() -> Self {
        Self {
            preset: "balanced".into(),
            applied_preset: "balanced".into(),
            console: "series-s".into(),
            resolution: "1664x936".into(),
            upscaler: "dlss".into(),
            upscaler_mode: "performance".into(),
            dlss_int8: "m-perf".into(),
            dlss_preset: "default".into(),
            frame_gen: "2x".into(),
            frame_generator: "xess".into(),
            frame_rate: "60".into(),
            display_mode: "borderless".into(),
            crowd_density: "25%".into(),
            traffic_density: "25%".into(),
            engine_boost: true,
            frame_warp: false,
            ds_triggers: false,
            ds_speaker: true,
            high_priority: true,
            rain_fix: true,
            residency_priority: true,
            pipeline_grace: true,
            ram_trim: true,
            audio_device_ms: "40".into(),
            prompts: "playstation".into(),
            perf_overlay: "simple".into(),
            skip_cleanup: false,
            close_on_launch: false,
            theme: "ember".into(),
            lang: "id".into(),
        }
    }
}

fn pick(value: &str, allowed: &[&str], fallback: &str) -> String {
    if allowed.contains(&value) {
        value.to_string()
    } else {
        fallback.to_string()
    }
}

impl LauncherSettings {
    fn sanitized(mut self) -> Self {
        let d = Self::default();
        self.preset = pick(
            &self.preset,
            &["low", "balanced", "lockdown1080", "high"],
            &d.preset,
        );
        self.applied_preset = pick(
            &self.applied_preset,
            &["low", "balanced", "lockdown1080", "high", ""],
            "",
        );
        self.console = pick(&self.console, &["series-s", "series-x"], &d.console);
        self.resolution = pick(
            &self.resolution,
            &[
                "1280x720",
                "1664x936",
                "1920x1080",
                "2560x1440",
                "3440x1440",
                "3840x2160",
            ],
            &d.resolution,
        );
        self.upscaler = pick(&self.upscaler, &["dlss", "fsr", "xess", "off"], &d.upscaler);
        self.upscaler_mode = pick(
            &self.upscaler_mode,
            &[
                "native",
                "ultra quality",
                "quality",
                "balanced",
                "performance",
                "ultra performance",
            ],
            &d.upscaler_mode,
        );
        self.dlss_int8 = pick(
            &self.dlss_int8,
            &["m-perf", "m-int8", "l-perf", "l-int8", "off"],
            &d.dlss_int8,
        );
        self.dlss_preset = pick(
            &self.dlss_preset,
            &["default", "K", "M", "L", "J"],
            &d.dlss_preset,
        );
        self.frame_gen = pick(&self.frame_gen, &["off", "2x", "3x", "4x"], &d.frame_gen);
        self.frame_generator = pick(
            &self.frame_generator,
            &["xess", "fsr", "dlss"],
            &d.frame_generator,
        );
        self.frame_rate = pick(&self.frame_rate, &["20", "30", "40", "60"], &d.frame_rate);
        self.display_mode = pick(
            &self.display_mode,
            &["borderless", "windowed"],
            &d.display_mode,
        );
        self.crowd_density = pick(
            &self.crowd_density,
            &["0%", "25%", "50%", "75%", "100%"],
            &d.crowd_density,
        );
        self.traffic_density = pick(
            &self.traffic_density,
            &["0%", "25%", "50%", "75%", "100%"],
            &d.traffic_density,
        );
        self.prompts = pick(
            &self.prompts,
            &["playstation", "xbox", "auto"],
            &d.prompts,
        );
        self.audio_device_ms = pick(
            &self.audio_device_ms,
            &["0", "40", "80", "120"],
            &d.audio_device_ms,
        );
        self.perf_overlay = pick(
            &self.perf_overlay,
            &["simple", "full", "off"],
            &d.perf_overlay,
        );
        self.theme = pick(
            &self.theme,
            &["ember", "obsidian", "sefruit", "zinc", "paper"],
            &d.theme,
        );
        self.lang = pick(&self.lang, &["id", "en"], &d.lang);
        self
    }
}

fn load_settings() -> (LauncherSettings, bool) {
    let path = root().join(SETTINGS_FILE);
    match fs::read_to_string(&path) {
        Ok(text) => (
            serde_json::from_str::<LauncherSettings>(text.trim_start_matches('\u{feff}'))
                .unwrap_or_default()
                .sanitized(),
            true,
        ),
        Err(_) => (LauncherSettings::default(), false),
    }
}

fn write_settings(s: &LauncherSettings) -> Result<(), String> {
    let text = serde_json::to_string_pretty(s).map_err(|e| e.to_string())?;
    fs::write(root().join(SETTINGS_FILE), text)
        .map_err(|e| format!("Could not save settings: {e}"))
}

// ---------------------------------------------------------------- game folder

fn valid_game_dir(dir: &Path) -> bool {
    dir.join(GAME_EXE).is_file()
}

fn resolve_game_dir() -> Option<PathBuf> {
    let root = root();
    if let Ok(saved) = fs::read_to_string(root.join("game-path.txt")) {
        let saved = saved
            .trim_start_matches('\u{feff}')
            .trim()
            .trim_matches('"')
            .to_string();
        if !saved.is_empty() && valid_game_dir(Path::new(&saved)) {
            return Some(PathBuf::from(saved));
        }
    }
    let mut candidates = vec![root.join("Game")];
    if let Some(parent) = root.parent() {
        candidates.push(parent.join("Game"));
    }
    candidates.into_iter().find(|c| valid_game_dir(c))
}

// ---------------------------------------------------------------- commands

#[derive(Serialize)]
struct AppState {
    root: String,
    version: String,
    settings: LauncherSettings,
    settings_saved: bool,
    game_dir: Option<String>,
    engine_ok: bool,
    engine_size_mb: f64,
    title_settings: HashMap<String, String>,
}

#[tauri::command]
fn get_state() -> AppState {
    let (settings, settings_saved) = load_settings();
    let engine_path = root().join(ENGINE_EXE);
    let engine_meta = fs::metadata(&engine_path).ok();
    let engine_ok = engine_meta.as_ref().is_some_and(|m| m.is_file());
    let engine_size_mb = engine_meta
        .map(|m| (m.len() as f64 / 1_048_576.0 * 10.0).round() / 10.0)
        .unwrap_or(0.0);
    AppState {
        root: root().display().to_string(),
        version: env!("CARGO_PKG_VERSION").to_string(),
        settings,
        settings_saved,
        game_dir: resolve_game_dir().map(|p| p.display().to_string()),
        engine_ok,
        engine_size_mb,
        title_settings: settings_ini::read_file(&settings_ini_path()),
    }
}

#[tauri::command]
async fn get_hardware() -> hw::Hardware {
    hw::detect()
}

#[derive(Serialize)]
struct CacheStatus {
    pipelines: u64,
    shaders: u64,
    size_mb: f64,
    warm: bool,
}

fn count_and_size(dir: &Path) -> (u64, u64) {
    let mut count = 0;
    let mut bytes = 0;
    let mut stack = vec![dir.to_path_buf()];
    while let Some(d) = stack.pop() {
        let Ok(entries) = fs::read_dir(&d) else { continue };
        for e in entries.flatten() {
            match e.metadata() {
                Ok(m) if m.is_dir() => stack.push(e.path()),
                Ok(m) => {
                    count += 1;
                    bytes += m.len();
                }
                Err(_) => {}
            }
        }
    }
    (count, bytes)
}

#[tauri::command]
async fn get_cache_status() -> CacheStatus {
    let cache = root().join("cache");
    let (pipelines, pipe_bytes) = count_and_size(&cache.join("pipelines").join("blobs"));
    let (shaders, sh_bytes) = count_and_size(&cache.join("shaders"));
    let total_mb = ((pipe_bytes + sh_bytes) as f64 / 1_048_576.0 * 10.0).round() / 10.0;
    CacheStatus {
        pipelines,
        shaders,
        size_mb: total_mb,
        warm: pipelines >= 2000,
    }
}

#[tauri::command]
async fn clear_shader_cache(running: State<'_, Running>) -> Result<(), String> {
    if is_running(running.inner()) {
        return Err("Close the game before clearing the shader cache.".into());
    }
    let cache = root().join("cache");
    for sub in ["pipelines", "shaders"] {
        let p = cache.join(sub);
        if p.is_dir() {
            fs::remove_dir_all(&p).map_err(|e| format!("Could not remove cache/{sub}: {e}"))?;
        }
    }
    Ok(())
}

#[derive(Serialize)]
struct LastSession {
    stamp: String,
    duration_s: String,
    exit: String,
    avg_gpu: String,
    peak_vram: String,
    min_free_vram: String,
    peak_temp: String,
    avg_power: String,
}

#[tauri::command]
fn get_last_session() -> Option<LastSession> {
    let text = fs::read_to_string(root().join("results.md")).ok()?;
    let line = text
        .lines()
        .rev()
        .find(|l| l.starts_with("| 2") && l.matches('|').count() >= 9)?;
    let cols: Vec<String> = line
        .trim()
        .trim_matches('|')
        .split('|')
        .map(|c| c.trim().to_string())
        .collect();
    if cols.len() < 8 {
        return None;
    }
    Some(LastSession {
        stamp: cols[0].clone(),
        duration_s: cols[1].clone(),
        exit: cols[2].clone(),
        avg_gpu: cols[3].clone(),
        peak_vram: cols[4].clone(),
        min_free_vram: cols[5].clone(),
        peak_temp: cols[6].clone(),
        avg_power: cols[7].clone(),
    })
}

#[tauri::command]
fn save_settings(settings: LauncherSettings) -> Result<LauncherSettings, String> {
    let (current, _) = load_settings();
    let mut s = settings.sanitized();
    s.applied_preset = current.applied_preset;
    write_settings(&s)?;
    Ok(s)
}

#[tauri::command]
fn get_title_settings() -> HashMap<String, String> {
    settings_ini::read_file(&settings_ini_path())
}

#[tauri::command]
fn set_title_setting(key: String, value: String) -> Result<HashMap<String, String>, String> {
    let ini = settings_ini_path();
    settings_ini::set_key(&ini, &key, &value)?;
    Ok(settings_ini::read_file(&ini))
}

#[tauri::command]
fn set_title_settings_batch(
    pairs: Vec<(String, String)>,
) -> Result<HashMap<String, String>, String> {
    let ini = settings_ini_path();
    settings_ini::set_many(&ini, &pairs)?;
    Ok(settings_ini::read_file(&ini))
}

#[derive(Serialize)]
struct PresetApplied {
    settings: LauncherSettings,
    title_settings: HashMap<String, String>,
}

#[tauri::command]
fn apply_preset_now(
    preset: String,
    settings: LauncherSettings,
) -> Result<PresetApplied, String> {
    let mut s = settings.sanitized();
    s.preset = pick(
        &preset,
        &["low", "balanced", "lockdown1080", "high"],
        "balanced",
    );
    let ini = settings_ini_path();
    fs::create_dir_all(title_data()).map_err(|e| e.to_string())?;
    if ini.is_file() {
        let _ = fs::copy(&ini, title_data().join("settings.ini.launcher-bak"));
    }
    fs::write(&ini, presets::settings_ini(&s.preset, &s))
        .map_err(|e| format!("Could not write settings.ini: {e}"))?;
    s.applied_preset = s.preset.clone();
    write_settings(&s)?;
    Ok(PresetApplied {
        settings: s,
        title_settings: settings_ini::read_file(&ini),
    })
}

#[tauri::command]
async fn pick_game_dir(app: tauri::AppHandle) -> Result<Option<String>, String> {
    let Some(picked) = app
        .dialog()
        .file()
        .set_title("Select the folder that contains game_scarlett_master.exe")
        .blocking_pick_folder()
    else {
        return Ok(None);
    };
    let dir = picked.into_path().map_err(|e| e.to_string())?;
    if !valid_game_dir(&dir) {
        return Err(format!(
            "game_scarlett_master.exe was not found in:\n{}",
            dir.display()
        ));
    }
    fs::write(root().join("game-path.txt"), dir.display().to_string())
        .map_err(|e| format!("Could not save game-path.txt: {e}"))?;
    Ok(Some(dir.display().to_string()))
}

#[tauri::command]
fn game_running(running: State<'_, Running>) -> bool {
    is_running(running.inner())
}

fn is_running(running: &Running) -> bool {
    let mut guard = running.0.lock().unwrap();
    let child_alive = match guard.as_mut() {
        Some(child) => match child.try_wait() {
            Ok(None) => true,
            _ => {
                *guard = None;
                false
            }
        },
        None => false,
    };
    if child_alive {
        return true;
    }
    // Check if SeFruitProject.exe was started externally or outlived run-sefruit.ps1.
    Command::new("tasklist.exe")
        .args(["/FI", "IMAGENAME eq SeFruitProject.exe", "/NH"])
        .creation_flags(CREATE_NO_WINDOW)
        .output()
        .ok()
        .is_some_and(|out| {
            String::from_utf8_lossy(&out.stdout)
                .to_ascii_lowercase()
                .contains("sefruitproject.exe")
        })
}

#[tauri::command]
fn launch(
    settings: LauncherSettings,
    running: State<'_, Running>,
    app: tauri::AppHandle,
) -> Result<(), String> {
    if is_running(running.inner()) {
        return Err("SeFruitProject is already running.".into());
    }
    let root = root();
    if !root.join(ENGINE_EXE).is_file() {
        return Err(format!(
            "{ENGINE_EXE} was not found next to the launcher ({}).",
            root.display()
        ));
    }
    if resolve_game_dir().is_none() {
        return Err("Game folder not set. Open System and choose the folder containing game_scarlett_master.exe.".into());
    }
    let script = root.join("run-sefruit.ps1");
    if !script.is_file() {
        return Err(format!("run-sefruit.ps1 was not found in {}", root.display()));
    }

    let (current, _) = load_settings();
    let mut s = settings.sanitized();
    s.applied_preset = current.applied_preset;

    if s.preset != s.applied_preset {
        let ini = settings_ini_path();
        fs::create_dir_all(title_data()).map_err(|e| e.to_string())?;
        if ini.is_file() {
            let _ = fs::copy(&ini, title_data().join("settings.ini.launcher-bak"));
        }
        fs::write(&ini, presets::settings_ini(&s.preset, &s))
            .map_err(|e| format!("Could not write settings.ini: {e}"))?;
        s.applied_preset = s.preset.clone();
    }
    write_settings(&s)?;

    let mut cmd = Command::new("powershell.exe");
    cmd.args(["-NoProfile", "-ExecutionPolicy", "Bypass", "-File"])
        .arg(&script);
    if s.skip_cleanup {
        cmd.arg("-SkipCleanup");
    }
    let child = cmd
        .current_dir(&root)
        .creation_flags(CREATE_NEW_CONSOLE)
        .spawn()
        .map_err(|e| format!("Could not start run-sefruit.ps1: {e}"))?;
    *running.0.lock().unwrap() = Some(child);

    if s.close_on_launch {
        app.exit(0);
    }
    Ok(())
}

#[tauri::command]
fn stop_game(running: State<'_, Running>) -> Result<(), String> {
    let _ = Command::new("taskkill.exe")
        .args(["/IM", ENGINE_EXE, "/F"])
        .creation_flags(CREATE_NO_WINDOW)
        .status();
    let mut guard = running.0.lock().unwrap();
    if let Some(mut child) = guard.take() {
        let _ = child.kill();
    }
    Ok(())
}

// ---------------------------------------------------------------- mods

#[tauri::command]
fn list_mods() -> Vec<mods::ModEntry> {
    mods::list_mods(&root().join("mods"))
}

#[tauri::command]
fn toggle_mod(
    file_name: String,
    enabled: bool,
    running: State<'_, Running>,
) -> Result<Vec<mods::ModEntry>, String> {
    if is_running(running.inner()) {
        return Err("Close the game before toggling mods.".into());
    }
    let dir = root().join("mods");
    mods::toggle_mod(&dir, &file_name, enabled)?;
    Ok(mods::list_mods(&dir))
}

#[tauri::command]
async fn add_mod(
    app: tauri::AppHandle,
    running: State<'_, Running>,
) -> Result<Option<Vec<mods::ModEntry>>, String> {
    if is_running(running.inner()) {
        return Err("Close the game before adding mods.".into());
    }
    let Some(picked) = app
        .dialog()
        .file()
        .set_title("Choose a .dll or .asi mod to install")
        .add_filter("Mod binaries", &["dll", "asi"])
        .blocking_pick_file()
    else {
        return Ok(None);
    };
    let path = picked.into_path().map_err(|e| e.to_string())?;
    let dir = root().join("mods");
    mods::install_mod_file(&dir, &path)?;
    Ok(Some(mods::list_mods(&dir)))
}

#[tauri::command]
fn delete_mod(file_name: String, running: State<'_, Running>) -> Result<Vec<mods::ModEntry>, String> {
    if is_running(running.inner()) {
        return Err("Close the game before deleting mods.".into());
    }
    let dir = root().join("mods");
    mods::delete_mod(&dir, &file_name)?;
    Ok(mods::list_mods(&dir))
}

// ---------------------------------------------------------------- runtimes & logs

#[derive(Serialize)]
struct RuntimesStatus {
    packages: Vec<runtimes::RuntimePackage>,
    nvprofile_applied: bool,
    script_ok: bool,
}

#[tauri::command]
fn get_runtimes_status() -> RuntimesStatus {
    let r = root();
    let (packages, nvprofile_applied) = runtimes::check_runtimes(&r);
    RuntimesStatus {
        packages,
        nvprofile_applied,
        script_ok: r.join("scripts").join("get-runtimes.ps1").is_file(),
    }
}

#[tauri::command]
async fn install_runtimes(components: Vec<String>) -> Result<RuntimesStatus, String> {
    let r = root();
    runtimes::run_get_runtimes(&r, &components)?;
    let (packages, nvprofile_applied) = runtimes::check_runtimes(&r);
    Ok(RuntimesStatus {
        packages,
        nvprofile_applied,
        script_ok: r.join("scripts").join("get-runtimes.ps1").is_file(),
    })
}

#[tauri::command]
async fn apply_nvprofile() -> Result<String, String> {
    let r = root();
    runtimes::apply_nvprofile(&r, &r.join(ENGINE_EXE))
}

#[tauri::command]
fn list_logs() -> Vec<runtimes::LogFileInfo> {
    runtimes::list_logs(&root())
}

#[tauri::command]
fn read_log(id: String, max_lines: Option<usize>) -> Result<String, String> {
    runtimes::read_log_tail(&root(), &id, max_lines.unwrap_or(500))
}

#[tauri::command]
async fn build_diagnostics() -> String {
    let hw = hw::detect();
    let (s, _) = load_settings();
    let ini = settings_ini::read_file(&settings_ini_path());
    let (pkgs, nvprof) = runtimes::check_runtimes(&root());
    let installed_rt: Vec<&str> = pkgs
        .iter()
        .filter(|p| p.installed)
        .map(|p| p.id.as_str())
        .collect();
    let mod_list = mods::list_mods(&root().join("mods"));
    let active_mods = mod_list.iter().filter(|m| m.enabled).count();
    let (pipelines, pipe_bytes) = count_and_size(&root().join("cache").join("pipelines").join("blobs"));
    let cache_mb = (pipe_bytes as f64 / 1_048_576.0).round();
    let session = get_last_session();

    let mut lines = vec![
        format!("SeFruitProject Diagnostics (Launcher v{}, Engine VODKA v0.7.7)", env!("CARGO_PKG_VERSION")),
        format!("OS        : {}", hw.os),
        format!("CPU       : {} ({} threads)", hw.cpu, hw.cpu_threads),
        format!(
            "GPU       : {} [{} / {}] ({:.1} GB VRAM, ~{:.2} GB usable)",
            hw.gpu, hw.gpu_vendor, hw.gpu_arch, hw.vram_gb, hw.usable_vram_gb
        ),
        format!("RAM       : {:.0} GB total ({:.1} GB free)", hw.ram_gb, hw.free_ram_gb),
        format!(
            "Profile   : preset={} | console={} | {} {} @ {} FPS",
            s.preset, s.console, s.resolution, s.display_mode, s.frame_rate
        ),
        format!(
            "Upscaling : {} ({}) | DLSS INT8={} | FG={} ({}) | FrameWarp={}",
            s.upscaler, s.upscaler_mode, s.dlss_int8, s.frame_gen, s.frame_generator, s.frame_warp
        ),
        format!(
            "INI Key   : texture_detail={} | vrs={} | lod_scale={} | perf_alerts={}",
            ini.get("texture_detail").map(String::as_str).unwrap_or("default"),
            ini.get("vrs_enabled").map(String::as_str).unwrap_or("default"),
            ini.get("lod_scale").map(String::as_str).unwrap_or("default"),
            ini.get("perf_alerts").map(String::as_str).unwrap_or("default"),
        ),
        format!("Runtimes  : {} | nvprofile={}", installed_rt.join(", "), nvprof),
        format!("Cache     : {} pipelines (~{} MB, {})", pipelines, cache_mb, if pipelines >= 2000 { "warm" } else { "cold" }),
        format!("Mods      : {}/{} enabled", active_mods, mod_list.len()),
    ];
    if let Some(ls) = session {
        lines.push(format!(
            "Last Run  : {} | {}s | Peak VRAM {} MiB | Peak Temp {} C | Exit {}",
            ls.stamp, ls.duration_s, ls.peak_vram, ls.peak_temp, ls.exit
        ));
    }
    lines.join("\n")
}

// ---------------------------------------------------------------- backups

#[derive(Serialize)]
struct Backup {
    name: String,
    size_mb: f64,
    has_saves: bool,
    restorable: bool,
}

fn backups_dir() -> PathBuf {
    root().join("backups")
}

fn copy_dir(src: &Path, dst: &Path) -> std::io::Result<()> {
    fs::create_dir_all(dst)?;
    for e in fs::read_dir(src)? {
        let e = e?;
        let target = dst.join(e.file_name());
        if e.file_type()?.is_dir() {
            copy_dir(&e.path(), &target)?;
        } else {
            fs::copy(e.path(), target)?;
        }
    }
    Ok(())
}

fn dir_size(dir: &Path) -> u64 {
    count_and_size(dir).1
}

#[repr(C)]
#[derive(Default)]
struct SystemTime {
    year: u16,
    month: u16,
    day_of_week: u16,
    day: u16,
    hour: u16,
    minute: u16,
    second: u16,
    millis: u16,
}

#[link(name = "kernel32")]
extern "system" {
    fn GetLocalTime(time: *mut SystemTime);
}

fn stamp() -> String {
    let mut t = SystemTime::default();
    unsafe { GetLocalTime(&mut t) };
    format!(
        "{:04}{:02}{:02}-{:02}{:02}{:02}",
        t.year, t.month, t.day, t.hour, t.minute, t.second
    )
}

fn valid_backup_name(name: &str) -> bool {
    !name.is_empty()
        && name
            .chars()
            .all(|c| c.is_ascii_alphanumeric() || c == '-' || c == '_' || c == '.')
        && !name.contains("..")
}

fn make_backup(prefix: &str) -> Result<String, String> {
    let data = title_data();
    let name = format!("{prefix}-{}", stamp());
    let dst = backups_dir().join(&name);
    fs::create_dir_all(&dst).map_err(|e| e.to_string())?;
    for sub in ["saves", "storage"] {
        let src = data.join(sub);
        if src.is_dir() {
            copy_dir(&src, &dst.join(sub)).map_err(|e| format!("Backup of {sub} failed: {e}"))?;
        }
    }
    for file in ["settings.ini"] {
        let src = data.join(file);
        if src.is_file() {
            fs::copy(&src, dst.join(file)).map_err(|e| e.to_string())?;
        }
    }
    let ls = root().join(SETTINGS_FILE);
    if ls.is_file() {
        let _ = fs::copy(&ls, dst.join(SETTINGS_FILE));
    }
    Ok(name)
}

#[tauri::command]
async fn list_backups() -> Vec<Backup> {
    let mut list: Vec<Backup> = fs::read_dir(backups_dir())
        .map(|rd| {
            rd.flatten()
                .filter(|e| e.path().is_dir())
                .map(|e| {
                    let path = e.path();
                    let name = e.file_name().to_string_lossy().into_owned();
                    let has_saves = path.join("saves").is_dir();
                    let restorable = has_saves
                        || path.join("storage").is_dir()
                        || path.join("settings.ini").is_file();
                    Backup {
                        name,
                        size_mb: (dir_size(&path) as f64 / 1_048_576.0 * 10.0).round() / 10.0,
                        has_saves,
                        restorable,
                    }
                })
                .collect()
        })
        .unwrap_or_default();
    fn key(name: &str) -> &str {
        name.get(name.len().saturating_sub(15)..).unwrap_or(name)
    }
    list.sort_by(|a, b| {
        b.restorable
            .cmp(&a.restorable)
            .then_with(|| key(&b.name).cmp(key(&a.name)))
    });
    list
}

#[tauri::command]
async fn create_backup() -> Result<String, String> {
    make_backup("backup")
}

#[tauri::command]
async fn restore_backup(name: String, running: State<'_, Running>) -> Result<String, String> {
    if is_running(running.inner()) {
        return Err("Close the game before restoring a backup.".into());
    }
    if !valid_backup_name(&name) {
        return Err("Invalid backup name.".into());
    }
    let src = backups_dir().join(&name);
    if !src.is_dir() {
        return Err("Backup not found.".into());
    }
    if !src.join("saves").is_dir()
        && !src.join("storage").is_dir()
        && !src.join("settings.ini").is_file()
    {
        return Err("This archive is a rollback folder, not a save backup.".into());
    }
    let safety = make_backup("pre-restore")?;
    let data = title_data();
    for sub in ["saves", "storage"] {
        let from = src.join(sub);
        if from.is_dir() {
            let to = data.join(sub);
            if to.is_dir() {
                fs::remove_dir_all(&to).map_err(|e| format!("Could not clear {sub}: {e}"))?;
            }
            copy_dir(&from, &to).map_err(|e| format!("Restore of {sub} failed: {e}"))?;
        }
    }
    let ini = src.join("settings.ini");
    if ini.is_file() {
        fs::copy(&ini, data.join("settings.ini")).map_err(|e| e.to_string())?;
    }
    let ls = src.join(SETTINGS_FILE);
    if ls.is_file() {
        let _ = fs::copy(&ls, root().join(SETTINGS_FILE));
    }
    Ok(safety)
}

#[tauri::command]
async fn delete_backup(name: String) -> Result<(), String> {
    if !valid_backup_name(&name) {
        return Err("Invalid backup name.".into());
    }
    fs::remove_dir_all(backups_dir().join(name)).map_err(|e| e.to_string())
}

#[tauri::command]
fn open_folder(which: String) -> Result<(), String> {
    let path = match which.as_str() {
        "root" => root(),
        "logs" => root().join("runs"),
        "backups" => backups_dir(),
        "mods" => root().join("mods"),
        "cache" => root().join("cache"),
        "data" => title_data(),
        "game" => resolve_game_dir().ok_or("Game folder not set.")?,
        _ => return Err("Unknown folder.".into()),
    };
    fs::create_dir_all(&path).ok();
    Command::new("explorer.exe")
        .arg(&path)
        .creation_flags(CREATE_NO_WINDOW)
        .spawn()
        .map(|_| ())
        .map_err(|e| e.to_string())
}

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .manage(Running(Mutex::new(None)))
        .invoke_handler(tauri::generate_handler![
            get_state,
            get_hardware,
            get_cache_status,
            clear_shader_cache,
            get_last_session,
            save_settings,
            get_title_settings,
            set_title_setting,
            set_title_settings_batch,
            apply_preset_now,
            pick_game_dir,
            game_running,
            launch,
            stop_game,
            list_mods,
            toggle_mod,
            add_mod,
            delete_mod,
            get_runtimes_status,
            install_runtimes,
            apply_nvprofile,
            list_logs,
            read_log,
            build_diagnostics,
            list_backups,
            create_backup,
            restore_backup,
            delete_backup,
            open_folder
        ])
        .run(tauri::generate_context!())
        .expect("error while running SeFruitProject Launcher");
}
