//! Comment-preserving INI parser and writer for data/7952987A/settings.ini.

use std::collections::HashMap;
use std::fs;
use std::path::Path;

/// Known keys that belong under `[picture]` in VODKA / SeFruitProject settings.ini.
const PICTURE_KEYS: &[&str] = &[
    "resolution",
    "display_mode",
    "hdr",
    "hdr_peak_brightness",
    "hdr_black_level",
    "hdr_brightness",
    "hdr_paper_white",
    "frame_rate",
    "upscaler",
    "upscaler_mode",
    "upscaler_sharpening",
    "upscaler_sharpener",
    "ray_reconstruction",
    "neural_rendering",
    "neural_rendering_scale",
    "frame_generation",
    "frame_generator",
    "reflex",
    "frame_warp",
    "frame_warp_reach",
    "texture_detail",
    "depth_of_field",
    "first_person",
    "first_person_fov",
    "vignette",
    "aim_vignette",
    "dark_edges",
    "heat_haze",
    "draw_scale",
    "crowd_density",
    "traffic_density",
    "scaling_mode",
    "taa",
    "motion_blur",
    "motion_blur_limit",
    "motion_blur_scale",
    "gamma",
    "sync_interval",
    "rain_fix",
    "panel_scale",
    "perf_alerts",
];

pub fn section_for_key(key: &str) -> &'static str {
    if PICTURE_KEYS.contains(&key) {
        "picture"
    } else {
        "untested"
    }
}

pub fn parse_ini(text: &str) -> HashMap<String, String> {
    let mut map = HashMap::new();
    for raw in text.lines() {
        let line = raw.trim();
        if line.is_empty() || line.starts_with(';') || line.starts_with('#') || line.starts_with('[')
        {
            continue;
        }
        if let Some((k, v)) = line.split_once('=') {
            let key = k.trim();
            let val = v.split(';').next().unwrap_or("").trim();
            if !key.is_empty() {
                map.insert(key.to_string(), val.to_string());
            }
        }
    }
    map
}

pub fn read_file(path: &Path) -> HashMap<String, String> {
    match fs::read_to_string(path) {
        Ok(text) => parse_ini(text.trim_start_matches('\u{feff}')),
        Err(_) => HashMap::new(),
    }
}

/// Updates or inserts `key = value` inside `section`, preserving comments and formatting.
/// If `value` is `"default"` or empty, removes the explicit override line cleanly.
pub fn update_ini_text(text: &str, section: &str, key: &str, value: &str) -> String {
    let remove = value.is_empty() || value.eq_ignore_ascii_case("default");
    let target_header = format!("[{section}]");
    let mut lines: Vec<String> = text.lines().map(|l| l.trim_end_matches('\r').to_string()).collect();

    let mut found_idx = None;
    for (i, line) in lines.iter().enumerate() {
        let trimmed = line.trim();
        if trimmed.starts_with(';') || trimmed.starts_with('#') || trimmed.starts_with('[') {
            continue;
        }
        if let Some((k, _)) = trimmed.split_once('=') {
            if k.trim().eq_ignore_ascii_case(key) {
                found_idx = Some(i);
                break;
            }
        }
    }

    if let Some(idx) = found_idx {
        if remove {
            lines.remove(idx);
        } else {
            lines[idx] = format!("{key} = {value}");
        }
    } else if !remove {
        // Insert at the end of the matching section (before the next `[section]`), or append a new section.
        let mut sec_start = None;
        let mut sec_end = lines.len();
        for (i, line) in lines.iter().enumerate() {
            let trimmed = line.trim();
            if trimmed.eq_ignore_ascii_case(&target_header) {
                sec_start = Some(i);
                continue;
            }
            if sec_start.is_some() && trimmed.starts_with('[') && trimmed.ends_with(']') {
                sec_end = i;
                break;
            }
        }
        if sec_start.is_some() {
            // Trim trailing blank lines inside the section so the key sits neatly with siblings.
            let mut insert_at = sec_end;
            while insert_at > 0 && lines[insert_at - 1].trim().is_empty() {
                insert_at -= 1;
            }
            lines.insert(insert_at, format!("{key} = {value}"));
        } else {
            if !lines.is_empty() && !lines.last().unwrap().trim().is_empty() {
                lines.push(String::new());
            }
            lines.push(target_header);
            lines.push(format!("{key} = {value}"));
        }
    }

    let mut out = lines.join("\n");
    if !out.ends_with('\n') {
        out.push('\n');
    }
    out
}

pub fn set_key(path: &Path, key: &str, value: &str) -> Result<(), String> {
    if !valid_key(key) {
        return Err(format!("Invalid setting key: {key}"));
    }
    if value.contains('\n') || value.contains('\r') {
        return Err("Setting value cannot contain newlines.".into());
    }
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Could not create data dir: {e}"))?;
    }
    let existing = fs::read_to_string(path).unwrap_or_default();
    let section = section_for_key(key);
    let updated = update_ini_text(existing.trim_start_matches('\u{feff}'), section, key, value.trim());
    fs::write(path, updated).map_err(|e| format!("Could not write settings.ini: {e}"))
}

pub fn set_many(path: &Path, pairs: &[(String, String)]) -> Result<(), String> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Could not create data dir: {e}"))?;
    }
    let mut text = fs::read_to_string(path)
        .unwrap_or_default()
        .trim_start_matches('\u{feff}')
        .to_string();
    for (key, value) in pairs {
        if !valid_key(key) {
            return Err(format!("Invalid setting key: {key}"));
        }
        if value.contains('\n') || value.contains('\r') {
            return Err("Setting value cannot contain newlines.".into());
        }
        text = update_ini_text(&text, section_for_key(key), key, value.trim());
    }
    fs::write(path, text).map_err(|e| format!("Could not write settings.ini: {e}"))
}

fn valid_key(k: &str) -> bool {
    !k.is_empty()
        && k.len() <= 64
        && k.chars()
            .all(|c| c.is_ascii_lowercase() || c.is_ascii_digit() || c == '_')
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn preserves_comments_and_updates_keys() {
        let src = "; header\n[picture]\nframe_rate = 60\nperf_alerts = off\n\n[untested]\n; shadows\nvrs_enabled = on\n";
        let out = update_ini_text(src, "picture", "perf_alerts", "auto");
        assert!(out.contains("; header\n"));
        assert!(out.contains("perf_alerts = auto\n"));
        assert!(out.contains("; shadows\nvrs_enabled = on\n"));

        let out2 = update_ini_text(&out, "picture", "rain_fix", "on");
        assert!(out2.contains("perf_alerts = auto\nrain_fix = on\n\n[untested]"));

        let out3 = update_ini_text(&out2, "picture", "rain_fix", "default");
        assert!(!out3.contains("rain_fix"));
    }

    #[test]
    fn parses_key_value_pairs() {
        let map = parse_ini("[picture]\n; comment\nupscaler_sharpening = 0.65\ntexture_detail = 1 level down\n");
        assert_eq!(map.get("upscaler_sharpening").map(String::as_str), Some("0.65"));
        assert_eq!(map.get("texture_detail").map(String::as_str), Some("1 level down"));
    }
}
