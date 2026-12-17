//! Safe mod discovery & enable/disable toggling for the mods/ folder.
//! Never loads mod binaries into the launcher; only inspects and renames `.dll`/`.asi` files.

use serde::Serialize;
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Serialize, Clone, Debug)]
pub struct ModEntry {
    pub name: String,
    pub file_name: String,
    pub kind: String,
    pub enabled: bool,
    pub size_kb: f64,
    pub is_core: bool,
}

const CORE_MODS: &[&str] = &["vram_guard", "perf_opt"];

fn safe_file_name(name: &str) -> bool {
    if name.is_empty()
        || name.ends_with(['.', ' '])
        || name.contains(['/', '\\', ':', '*', '?', '"', '<', '>', '|'])
        || name.chars().any(char::is_control)
    {
        return false;
    }
    let stem = name.split('.').next().unwrap_or_default().to_ascii_uppercase();
    !matches!(
        stem.as_str(),
        "CON" | "PRN" | "AUX" | "NUL" | "CONIN$" | "CONOUT$"
    )
}

fn parse_mod_filename(file_name: &str) -> Option<(String, &'static str, bool)> {
    let lower = file_name.to_ascii_lowercase();
    if let Some(stem) = lower.strip_suffix(".dll.disabled") {
        if !stem.is_empty() {
            let orig = &file_name[..file_name.len() - ".dll.disabled".len()];
            return Some((orig.to_string(), "DLL", false));
        }
    } else if let Some(stem) = lower.strip_suffix(".asi.disabled") {
        if !stem.is_empty() {
            let orig = &file_name[..file_name.len() - ".asi.disabled".len()];
            return Some((orig.to_string(), "ASI", false));
        }
    } else if let Some(stem) = lower.strip_suffix(".dll") {
        if !stem.is_empty() {
            let orig = &file_name[..file_name.len() - ".dll".len()];
            return Some((orig.to_string(), "DLL", true));
        }
    } else if let Some(stem) = lower.strip_suffix(".asi") {
        if !stem.is_empty() {
            let orig = &file_name[..file_name.len() - ".asi".len()];
            return Some((orig.to_string(), "ASI", true));
        }
    }
    None
}

pub fn list_mods(mods_dir: &Path) -> Vec<ModEntry> {
    let Ok(rd) = fs::read_dir(mods_dir) else {
        return Vec::new();
    };
    let mut entries = Vec::new();
    for entry in rd.flatten() {
        let Ok(meta) = entry.metadata() else { continue };
        if !meta.is_file() {
            continue;
        }
        let file_name = entry.file_name().to_string_lossy().into_owned();
        let Some((name, kind, enabled)) = parse_mod_filename(&file_name) else {
            continue;
        };
        let lower_name = name.to_ascii_lowercase();
        let is_core = CORE_MODS.contains(&lower_name.as_str());
        entries.push(ModEntry {
            name,
            file_name,
            kind: kind.to_string(),
            enabled,
            size_kb: (meta.len() as f64 / 1024.0 * 10.0).round() / 10.0,
            is_core,
        });
    }
    entries.sort_by(|a, b| {
        b.is_core
            .cmp(&a.is_core)
            .then_with(|| b.enabled.cmp(&a.enabled))
            .then_with(|| a.name.to_ascii_lowercase().cmp(&b.name.to_ascii_lowercase()))
    });
    entries
}

pub fn toggle_mod(mods_dir: &Path, file_name: &str, enable: bool) -> Result<String, String> {
    if !safe_file_name(file_name) {
        return Err("Invalid mod filename.".into());
    }
    let Some((_, _, currently_enabled)) = parse_mod_filename(file_name) else {
        return Err("Only .dll and .asi mod files can be toggled.".into());
    };
    let src = mods_dir.join(file_name);
    if !src.is_file() {
        return Err(format!("Mod not found: {file_name}"));
    }
    if currently_enabled == enable {
        return Ok(file_name.to_string());
    }
    let next_name = if enable {
        file_name
            .strip_suffix(".disabled")
            .or_else(|| file_name.strip_suffix(".DISABLED"))
            .ok_or("Mod is already enabled.")?
            .to_string()
    } else {
        format!("{file_name}.disabled")
    };
    let dst = mods_dir.join(&next_name);
    if dst.exists() {
        return Err(format!("Target already exists: {next_name}"));
    }
    fs::rename(&src, &dst).map_err(|e| format!("Could not toggle mod: {e}"))?;
    Ok(next_name)
}

pub fn install_mod_file(mods_dir: &Path, source: &Path) -> Result<String, String> {
    let file_name = source
        .file_name()
        .and_then(|n| n.to_str())
        .ok_or("Invalid file path.")?;
    if !safe_file_name(file_name) {
        return Err("Unsafe mod filename.".into());
    }
    let lower = file_name.to_ascii_lowercase();
    if !lower.ends_with(".dll") && !lower.ends_with(".asi") {
        return Err("Only .dll and .asi files are supported.".into());
    }
    fs::create_dir_all(mods_dir).map_err(|e| format!("Could not create mods folder: {e}"))?;
    let dst: PathBuf = mods_dir.join(file_name);
    fs::copy(source, &dst).map_err(|e| format!("Could not copy mod: {e}"))?;
    Ok(file_name.to_string())
}

pub fn delete_mod(mods_dir: &Path, file_name: &str) -> Result<(), String> {
    if !safe_file_name(file_name) || parse_mod_filename(file_name).is_none() {
        return Err("Invalid mod filename.".into());
    }
    let target = mods_dir.join(file_name);
    if !target.is_file() {
        return Err("Mod file not found.".into());
    }
    fs::remove_file(&target).map_err(|e| format!("Could not delete mod: {e}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_enabled_and_disabled_mods() {
        assert_eq!(parse_mod_filename("vram_guard.dll"), Some(("vram_guard".into(), "DLL", true)));
        assert_eq!(parse_mod_filename("MenyooDX12.dll.disabled"), Some(("MenyooDX12".into(), "DLL", false)));
        assert_eq!(parse_mod_filename("custom.asi"), Some(("custom".into(), "ASI", true)));
        assert_eq!(parse_mod_filename("custom.asi.disabled"), Some(("custom".into(), "ASI", false)));
        assert_eq!(parse_mod_filename("readme.txt"), None);
    }

    #[test]
    fn rejects_path_traversal() {
        assert!(!safe_file_name("../evil.dll"));
        assert!(!safe_file_name("sub\\evil.dll"));
        assert!(!safe_file_name("CON.dll"));
        assert!(safe_file_name("perf_opt.dll"));
    }
}
