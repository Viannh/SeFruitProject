#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod hw;
mod presets;

use serde::{Deserialize, Serialize};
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

// ---------------------------------------------------------------- settings

#[derive(Serialize, Deserialize, Clone, Debug)]
#[serde(default)]
struct LauncherSettings {
    preset: String,
    applied_preset: String,
    resolution: String,
    upscaler: String,
    upscaler_mode: String,
    frame_gen: String,
    frame_rate: String,
    display_mode: String,
    crowd_density: String,
    traffic_density: String,
    engine_boost: bool,
    frame_warp: bool,
    ds_triggers: bool,
    high_priority: bool,
    close_on_launch: bool,
}

impl Default for LauncherSettings {
    fn default() -> Self {
        Self {
            preset: "balanced".into(),
            // The shipped settings.ini is already the Balanced (936p Medium) preset.
            applied_preset: "balanced".into(),
            resolution: "1664x936".into(),
            upscaler: "dlss".into(),
            upscaler_mode: "performance".into(),
            frame_gen: "2x".into(),
            frame_rate: "60".into(),
            display_mode: "borderless".into(),
            crowd_density: "25%".into(),
            traffic_density: "25%".into(),
            engine_boost: true,
            frame_warp: false,
            ds_triggers: false,
            high_priority: true,
            close_on_launch: false,
        }
    }
}

fn pick(value: &str, allowed: &[&str], fallback: &str) -> String {
    if allowed.contains(&value) { value.to_string() } else { fallback.to_string() }
}

impl LauncherSettings {
    fn sanitized(mut self) -> Self {
        let d = Self::default();
        self.preset = pick(&self.preset, &["low", "balanced", "high"], &d.preset);
        self.applied_preset = pick(&self.applied_preset, &["low", "balanced", "high", ""], "");
        self.resolution = pick(&self.resolution, &["1280x720", "1664x936", "1920x1080"], &d.resolution);
        self.upscaler = pick(&self.upscaler, &["dlss", "fsr", "xess", "off"], &d.upscaler);
        self.upscaler_mode = pick(
            &self.upscaler_mode,
            &["quality", "balanced", "performance", "ultra performance"],
            &d.upscaler_mode,
        );
        self.frame_gen = pick(&self.frame_gen, &["off", "2x"], &d.frame_gen);
        self.frame_rate = pick(&self.frame_rate, &["30", "40", "60"], &d.frame_rate);
        self.display_mode = pick(&self.display_mode, &["borderless", "windowed"], &d.display_mode);
        self.crowd_density = pick(&self.crowd_density, &["25%", "50%", "75%", "100%"], &d.crowd_density);
        self.traffic_density = pick(&self.traffic_density, &["25%", "50%", "75%", "100%"], &d.traffic_density);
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
    fs::write(root().join(SETTINGS_FILE), text).map_err(|e| format!("Could not save settings: {e}"))
}

// ---------------------------------------------------------------- game folder

fn valid_game_dir(dir: &Path) -> bool {
    dir.join(GAME_EXE).is_file()
}

fn resolve_game_dir() -> Option<PathBuf> {
    let root = root();
    if let Ok(saved) = fs::read_to_string(root.join("game-path.txt")) {
        let saved = saved.trim_start_matches('\u{feff}').trim().trim_matches('"').to_string();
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
}

#[tauri::command]
fn get_state() -> AppState {
    let (settings, settings_saved) = load_settings();
    AppState {
        root: root().display().to_string(),
        version: env!("CARGO_PKG_VERSION").to_string(),
        settings,
        settings_saved,
        game_dir: resolve_game_dir().map(|p| p.display().to_string()),
        engine_ok: root().join(ENGINE_EXE).is_file(),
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
    warm: bool,
}

fn count_files(dir: &Path) -> u64 {
    let mut total = 0;
    let mut stack = vec![dir.to_path_buf()];
    while let Some(d) = stack.pop() {
        let Ok(entries) = fs::read_dir(&d) else { continue };
        for e in entries.flatten() {
            match e.file_type() {
                Ok(t) if t.is_dir() => stack.push(e.path()),
                Ok(_) => total += 1,
                Err(_) => {}
            }
        }
    }
    total
}

#[tauri::command]
async fn get_cache_status() -> CacheStatus {
    let cache = root().join("cache");
    let pipelines = count_files(&cache.join("pipelines").join("blobs"));
    let shaders = count_files(&cache.join("shaders"));
    CacheStatus { pipelines, shaders, warm: pipelines >= 2000 }
}

#[derive(Serialize)]
struct LastSession {
    stamp: String,
    duration_s: String,
    exit: String,
    avg_gpu: String,
    peak_vram: String,
    peak_temp: String,
}

#[tauri::command]
fn get_last_session() -> Option<LastSession> {
    let text = fs::read_to_string(root().join("results.md")).ok()?;
    let line = text
        .lines()
        .rev()
        .find(|l| l.starts_with("| 2") && l.matches('|').count() >= 9)?;
    let cols: Vec<String> = line.trim().trim_matches('|').split('|').map(|c| c.trim().to_string()).collect();
    if cols.len() < 7 {
        return None;
    }
    Some(LastSession {
        stamp: cols[0].clone(),
        duration_s: cols[1].clone(),
        exit: cols[2].clone(),
        avg_gpu: cols[3].clone(),
        peak_vram: cols[4].clone(),
        peak_temp: cols[6].clone(),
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
async fn pick_game_dir(app: tauri::AppHandle) -> Result<Option<String>, String> {
    let Some(picked) = app.dialog().file().set_title("Select the folder that contains game_scarlett_master.exe").blocking_pick_folder() else {
        return Ok(None);
    };
    let dir = picked.into_path().map_err(|e| e.to_string())?;
    if !valid_game_dir(&dir) {
        return Err(format!("game_scarlett_master.exe was not found in:\n{}", dir.display()));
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
    match guard.as_mut() {
        Some(child) => match child.try_wait() {
            Ok(None) => true,
            _ => {
                *guard = None;
                false
            }
        },
        None => false,
    }
}

#[tauri::command]
fn launch(settings: LauncherSettings, running: State<'_, Running>, app: tauri::AppHandle) -> Result<(), String> {
    if is_running(running.inner()) {
        return Err("SeFruitProject is already running.".into());
    }
    let root = root();
    if !root.join(ENGINE_EXE).is_file() {
        return Err(format!("{ENGINE_EXE} was not found next to the launcher ({}).", root.display()));
    }
    if resolve_game_dir().is_none() {
        return Err("Game folder not set. Open Settings and choose the folder that contains game_scarlett_master.exe.".into());
    }
    let script = root.join("run-sefruit.ps1");
    if !script.is_file() {
        return Err(format!("run-sefruit.ps1 was not found in {}", root.display()));
    }

    let (current, _) = load_settings();
    let mut s = settings.sanitized();
    s.applied_preset = current.applied_preset;

    // Graphics presets rewrite settings.ini only when the preset actually changed,
    // so tweaks made in the in-game F10 menu survive normal launches.
    if s.preset != s.applied_preset {
        let ini = title_data().join("settings.ini");
        fs::create_dir_all(title_data()).map_err(|e| e.to_string())?;
        if ini.is_file() {
            let _ = fs::copy(&ini, title_data().join("settings.ini.launcher-bak"));
        }
        fs::write(&ini, presets::settings_ini(&s.preset, &s))
            .map_err(|e| format!("Could not write settings.ini: {e}"))?;
        s.applied_preset = s.preset.clone();
    }
    write_settings(&s)?;

    let child = Command::new("powershell.exe")
        .args(["-NoProfile", "-ExecutionPolicy", "Bypass", "-File"])
        .arg(&script)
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

// ---------------------------------------------------------------- backups

#[derive(Serialize)]
struct Backup {
    name: String,
    size_mb: f64,
    has_saves: bool,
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
    let mut total = 0;
    let mut stack = vec![dir.to_path_buf()];
    while let Some(d) = stack.pop() {
        let Ok(entries) = fs::read_dir(&d) else { continue };
        for e in entries.flatten() {
            match e.metadata() {
                Ok(m) if m.is_dir() => stack.push(e.path()),
                Ok(m) => total += m.len(),
                Err(_) => {}
            }
        }
    }
    total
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
    format!("{:04}{:02}{:02}-{:02}{:02}{:02}", t.year, t.month, t.day, t.hour, t.minute, t.second)
}

fn valid_backup_name(name: &str) -> bool {
    !name.is_empty() && name.chars().all(|c| c.is_ascii_alphanumeric() || c == '-' || c == '_')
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
                    Backup {
                        name: e.file_name().to_string_lossy().into_owned(),
                        size_mb: (dir_size(&path) as f64 / 1_048_576.0 * 10.0).round() / 10.0,
                        has_saves: path.join("saves").is_dir(),
                    }
                })
                .collect()
        })
        .unwrap_or_default();
    // Names end with the YYYYMMDD-HHMMSS stamp: newest first.
    fn key(name: &str) -> &str {
        name.get(name.len().saturating_sub(15)..).unwrap_or(name)
    }
    list.sort_by(|a, b| key(&b.name).cmp(key(&a.name)));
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
            get_last_session,
            save_settings,
            pick_game_dir,
            game_running,
            launch,
            list_backups,
            create_backup,
            restore_backup,
            delete_backup,
            open_folder
        ])
        .run(tauri::generate_context!())
        .expect("error while running SeFruitProject Launcher");
}
