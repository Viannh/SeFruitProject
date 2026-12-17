//! Runtime package inspection, installation runner, log reader, and triage builder.

use serde::Serialize;
use std::fs;
use std::os::windows::process::CommandExt;
use std::path::{Path, PathBuf};
use std::process::Command;

const CREATE_NEW_CONSOLE: u32 = 0x0000_0010;
const CREATE_NO_WINDOW: u32 = 0x0800_0000;

#[derive(Serialize, Clone, Debug)]
pub struct RuntimePackage {
    pub id: String,
    pub label: String,
    pub detail: String,
    pub required_for: String,
    pub installed: bool,
    pub optional: bool,
}

#[derive(Serialize, Clone, Debug)]
pub struct LogFileInfo {
    pub id: String,
    pub label: String,
    pub size_kb: f64,
}

struct RuntimeSpec {
    id: &'static str,
    label: &'static str,
    detail: &'static str,
    required_for: &'static str,
    optional: bool,
    files: &'static [&'static str],
}

const RUNTIME_SPECS: &[RuntimeSpec] = &[
    RuntimeSpec {
        id: "D3D12",
        label: "Direct3D 12 Agility SDK 1.620.2",
        detail: "Required graphics runtime (D3D12Core.dll)",
        required_for: "all",
        optional: false,
        files: &["D3D12/D3D12Core.dll"],
    },
    RuntimeSpec {
        id: "SDL3",
        label: "SDL3 Windowing & Gamepad Runtime",
        detail: "Required input, DualSense, and window host",
        required_for: "all",
        optional: false,
        files: &["SDL3.dll"],
    },
    RuntimeSpec {
        id: "DLSS",
        label: "NVIDIA DLSS 310.9.16",
        detail: "Super Resolution for NVIDIA RTX cards",
        required_for: "nvidia",
        optional: false,
        files: &["dlss/nvngx_dlss.dll"],
    },
    RuntimeSpec {
        id: "DLSSINT8",
        label: "DLSS INT8 Accelerator 0.4.3",
        detail: "Fast INT8 Preset M/L path for RTX 20/30 cards",
        required_for: "nvidia",
        optional: false,
        files: &["dlss-int8/dlssg_sm86.dll"],
    },
    RuntimeSpec {
        id: "FSR",
        label: "AMD FidelityFX FSR 3.1.6",
        detail: "Cross-vendor upscaling and frame generation",
        required_for: "all",
        optional: false,
        files: &["fsr/amd_fidelityfx_loader_dx12.dll"],
    },
    RuntimeSpec {
        id: "XeSS",
        label: "Intel XeSS 3.0.2 + XeSS FG",
        detail: "Cross-vendor XeSS upscaling and 2x Frame Gen",
        required_for: "all",
        optional: false,
        files: &["xess/libxess.dll", "xess/libxess_fg.dll", "xess/libxell.dll"],
    },
    RuntimeSpec {
        id: "DLSSLATEWARP",
        label: "NVIDIA Reflex 2 Frame Warp 310.7",
        detail: "Optional camera latency warp (nvngx_latewarp.dll)",
        required_for: "nvidia",
        optional: true,
        files: &["dlss/nvngx_latewarp.dll"],
    },
    RuntimeSpec {
        id: "DLSSRR",
        label: "NVIDIA DLSS Ray Reconstruction",
        detail: "Optional denoiser (high VRAM cost, 8 GB+ GPUs)",
        required_for: "nvidia",
        optional: true,
        files: &["dlss/nvngx_dlssd.dll"],
    },
    RuntimeSpec {
        id: "Streamline",
        label: "NVIDIA Streamline 2.14.16",
        detail: "Optional DLSS Frame Generation host (RTX 40/50)",
        required_for: "nvidia",
        optional: true,
        files: &["streamline/sl.interposer.dll"],
    },
];

pub fn check_runtimes(root: &Path) -> (Vec<RuntimePackage>, bool) {
    let packages = RUNTIME_SPECS
        .iter()
        .map(|s| {
            let installed = s.files.iter().all(|rel| root.join(rel).is_file());
            RuntimePackage {
                id: s.id.to_string(),
                label: s.label.to_string(),
                detail: s.detail.to_string(),
                required_for: s.required_for.to_string(),
                installed,
                optional: s.optional,
            }
        })
        .collect();
    let nvprofile_applied = root.join(".nvprofile-applied").is_file();
    (packages, nvprofile_applied)
}

pub fn run_get_runtimes(root: &Path, components: &[String]) -> Result<(), String> {
    let script = root.join("scripts").join("get-runtimes.ps1");
    if !script.is_file() {
        return Err(format!(
            "Runtime downloader not found: {}",
            script.display()
        ));
    }
    let valid_ids: Vec<&str> = RUNTIME_SPECS.iter().map(|s| s.id).collect();
    let selected: Vec<String> = components
        .iter()
        .filter(|c| valid_ids.contains(&c.as_str()) || c.as_str() == "MFG")
        .cloned()
        .collect();
    if selected.is_empty() {
        return Err("No valid runtime components selected.".into());
    }
    let joined = selected.join(",");
    let status = Command::new("powershell.exe")
        .args([
            "-NoProfile",
            "-ExecutionPolicy",
            "Bypass",
            "-File",
        ])
        .arg(&script)
        .args(["-Destination"])
        .arg(root)
        .args(["-Components", &joined])
        .current_dir(root)
        .creation_flags(CREATE_NEW_CONSOLE)
        .status()
        .map_err(|e| format!("Could not run get-runtimes.ps1: {e}"))?;
    if !status.success() {
        return Err(format!(
            "Runtime install exited with code {}.",
            status.code().unwrap_or(-1)
        ));
    }
    Ok(())
}

pub fn apply_nvprofile(root: &Path, engine_exe: &Path) -> Result<String, String> {
    if !engine_exe.is_file() {
        return Err("SeFruitProject.exe not found.".into());
    }
    let out = Command::new(engine_exe)
        .arg("nvprofile")
        .current_dir(root)
        .creation_flags(CREATE_NO_WINDOW)
        .output()
        .map_err(|e| format!("Could not run nvprofile: {e}"))?;
    let combined = format!(
        "{}{}",
        String::from_utf8_lossy(&out.stdout),
        String::from_utf8_lossy(&out.stderr)
    );
    if !out.status.success() {
        return Err(format!("nvprofile failed: {}", combined.trim()));
    }
    let _ = fs::write(root.join(".nvprofile-applied"), "applied-by-launcher\n");
    Ok(if combined.trim().is_empty() {
        "NVIDIA driver shader heap profile applied.".into()
    } else {
        combined.trim().to_string()
    })
}

pub fn list_logs(root: &Path) -> Vec<LogFileInfo> {
    let mut out = Vec::new();
    let live = root.join("logs").join("play.log");
    if let Ok(meta) = fs::metadata(&live) {
        out.push(LogFileInfo {
            id: "logs/play.log".into(),
            label: "Latest play.log (live)".into(),
            size_kb: (meta.len() as f64 / 1024.0 * 10.0).round() / 10.0,
        });
    }
    let runs = root.join("runs");
    if let Ok(rd) = fs::read_dir(&runs) {
        let mut run_logs: Vec<(String, u64)> = rd
            .flatten()
            .filter_map(|e| {
                let name = e.file_name().to_string_lossy().into_owned();
                if !name.ends_with(".log") {
                    return None;
                }
                let size = e.metadata().ok()?.len();
                Some((name, size))
            })
            .collect();
        run_logs.sort_by(|a, b| b.0.cmp(&a.0));
        for (name, size) in run_logs.into_iter().take(25) {
            out.push(LogFileInfo {
                id: format!("runs/{name}"),
                label: name,
                size_kb: (size as f64 / 1024.0 * 10.0).round() / 10.0,
            });
        }
    }
    out
}

pub fn resolve_safe_log(root: &Path, id: &str) -> Result<PathBuf, String> {
    if id == "logs/play.log" {
        return Ok(root.join("logs").join("play.log"));
    }
    if let Some(name) = id.strip_prefix("runs/") {
        if !name.is_empty()
            && !name.contains(['/', '\\', ':', '*'])
            && !name.contains("..")
            && name.ends_with(".log")
        {
            return Ok(root.join("runs").join(name));
        }
    }
    Err("Invalid log file identifier.".into())
}

pub fn read_log_tail(root: &Path, id: &str, max_lines: usize) -> Result<String, String> {
    let path = resolve_safe_log(root, id)?;
    let raw = fs::read(&path).map_err(|e| format!("Could not read log: {e}"))?;
    // Read up to the last 256 KB so huge play logs never stall the UI.
    let slice = if raw.len() > 262_144 {
        &raw[raw.len() - 262_144..]
    } else {
        &raw[..]
    };
    let text = String::from_utf8_lossy(slice);
    let lines: Vec<&str> = text.lines().collect();
    let limit = max_lines.clamp(50, 2000);
    let start = lines.len().saturating_sub(limit);
    Ok(lines[start..].join("\n"))
}
