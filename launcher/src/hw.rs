//! Hardware detection from the registry and kernel32, no WMI / no extra processes.

use serde::Serialize;
use winreg::enums::{HKEY_LOCAL_MACHINE, KEY_READ};
use winreg::RegKey;

#[derive(Serialize)]
pub struct Hardware {
    pub cpu: String,
    pub cpu_threads: usize,
    pub gpu: String,
    pub gpu_vendor: String,
    pub vram_gb: f64,
    pub ram_gb: f64,
    pub os: String,
    pub recommended: String,
    pub reason: String,
}

#[repr(C)]
struct MemoryStatusEx {
    length: u32,
    memory_load: u32,
    total_phys: u64,
    avail_phys: u64,
    total_page_file: u64,
    avail_page_file: u64,
    total_virtual: u64,
    avail_virtual: u64,
    avail_extended_virtual: u64,
}

#[link(name = "kernel32")]
extern "system" {
    fn GlobalMemoryStatusEx(buffer: *mut MemoryStatusEx) -> i32;
}

const GIB: f64 = 1024.0 * 1024.0 * 1024.0;
const DISPLAY_CLASS: &str =
    r"SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}";

fn cpu_name() -> String {
    RegKey::predef(HKEY_LOCAL_MACHINE)
        .open_subkey(r"HARDWARE\DESCRIPTION\System\CentralProcessor\0")
        .and_then(|k| k.get_value::<String, _>("ProcessorNameString"))
        .map(|s| s.split_whitespace().collect::<Vec<_>>().join(" "))
        .unwrap_or_else(|_| "Unknown CPU".into())
}

fn adapter_memory(key: &RegKey) -> u64 {
    if let Ok(v) = key.get_value::<u64, _>("HardwareInformation.qwMemorySize") {
        return v;
    }
    if let Ok(v) = key.get_value::<u32, _>("HardwareInformation.MemorySize") {
        return v as u64;
    }
    if let Ok(raw) = key.get_raw_value("HardwareInformation.MemorySize") {
        let b = &raw.bytes;
        if b.len() >= 8 {
            return u64::from_le_bytes([b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]]);
        }
        if b.len() >= 4 {
            return u32::from_le_bytes([b[0], b[1], b[2], b[3]]) as u64;
        }
    }
    0
}

/// The display adapter with the most dedicated memory (the discrete GPU on laptops).
fn gpu() -> (String, u64) {
    let Ok(class) = RegKey::predef(HKEY_LOCAL_MACHINE).open_subkey_with_flags(DISPLAY_CLASS, KEY_READ) else {
        return ("Unknown GPU".into(), 0);
    };
    let mut best: Option<(String, u64)> = None;
    for name in class.enum_keys().flatten() {
        if name.len() != 4 || !name.chars().all(|c| c.is_ascii_digit()) {
            continue;
        }
        let Ok(key) = class.open_subkey_with_flags(&name, KEY_READ) else { continue };
        let Ok(desc) = key.get_value::<String, _>("DriverDesc") else { continue };
        let lower = desc.to_ascii_lowercase();
        if lower.contains("basic display") || lower.contains("remote") || lower.contains("virtual") {
            continue;
        }
        let mem = adapter_memory(&key);
        if best.as_ref().map_or(true, |(_, m)| mem > *m) {
            best = Some((desc, mem));
        }
    }
    best.unwrap_or_else(|| ("Unknown GPU".into(), 0))
}

fn ram_bytes() -> u64 {
    let mut s = MemoryStatusEx {
        length: std::mem::size_of::<MemoryStatusEx>() as u32,
        memory_load: 0,
        total_phys: 0,
        avail_phys: 0,
        total_page_file: 0,
        avail_page_file: 0,
        total_virtual: 0,
        avail_virtual: 0,
        avail_extended_virtual: 0,
    };
    if unsafe { GlobalMemoryStatusEx(&mut s) } != 0 { s.total_phys } else { 0 }
}

fn os_name() -> String {
    let Ok(k) = RegKey::predef(HKEY_LOCAL_MACHINE).open_subkey(r"SOFTWARE\Microsoft\Windows NT\CurrentVersion") else {
        return "Windows".into();
    };
    let mut product: String = k.get_value("ProductName").unwrap_or_else(|_| "Windows".into());
    let build: u32 = k
        .get_value::<String, _>("CurrentBuild")
        .ok()
        .and_then(|b| b.trim().parse().ok())
        .unwrap_or(0);
    // Windows 11 still reports "Windows 10" in ProductName.
    if build >= 22000 {
        product = product.replace("Windows 10", "Windows 11");
    }
    match k.get_value::<String, _>("DisplayVersion") {
        Ok(v) if !v.is_empty() => format!("{product} {v}"),
        _ => product,
    }
}

fn round1(v: f64) -> f64 {
    (v * 10.0).round() / 10.0
}

pub fn detect() -> Hardware {
    let (gpu, vram) = gpu();
    let lower = gpu.to_ascii_lowercase();
    let gpu_vendor = if lower.contains("nvidia") || lower.contains("geforce") || lower.contains("rtx") {
        "nvidia"
    } else if lower.contains("amd") || lower.contains("radeon") {
        "amd"
    } else if lower.contains("intel") || lower.contains("arc") {
        "intel"
    } else {
        "other"
    };
    let vram_gb = round1(vram as f64 / GIB);
    let ram_gb = (ram_bytes() as f64 / GIB).round();

    let (recommended, reason) = if vram_gb > 0.0 && vram_gb < 5.5 {
        ("low", format!("{vram_gb} GB VRAM: trimmed textures, shadows and RT to stay inside the memory budget."))
    } else if vram_gb < 9.5 || ram_gb < 16.0 {
        ("balanced", format!("{vram_gb} GB VRAM / {ram_gb} GB RAM: 936p Medium, the tested 6-8 GB sweet spot."))
    } else {
        ("high", format!("{vram_gb} GB VRAM: enough headroom for High quality at 1080p."))
    };

    Hardware {
        cpu: cpu_name(),
        cpu_threads: std::thread::available_parallelism().map(|n| n.get()).unwrap_or(0),
        gpu,
        gpu_vendor: gpu_vendor.into(),
        vram_gb,
        ram_gb,
        os: os_name(),
        recommended: recommended.into(),
        reason,
    }
}
