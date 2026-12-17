//! Hardware detection from the registry and kernel32, no WMI / no extra processes.

use serde::Serialize;
use winreg::enums::{HKEY_LOCAL_MACHINE, KEY_READ};
use winreg::RegKey;

#[derive(Serialize, Clone, Debug)]
pub struct Hardware {
    pub cpu: String,
    pub cpu_threads: usize,
    pub gpu: String,
    pub gpu_vendor: String,
    pub gpu_arch: String,
    pub vram_bytes: u64,
    pub vram_gb: f64,
    pub usable_vram_gb: f64,
    pub ram_gb: f64,
    pub free_ram_gb: f64,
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

fn is_virtual_adapter(lower: &str) -> bool {
    lower.contains("basic display")
        || lower.contains("remote")
        || lower.contains("virtual")
        || lower.contains("parsec")
        || lower.contains("citrix")
        || lower.contains("meta")
}

/// The display adapter with the most dedicated memory (preferring discrete GPUs on laptops).
fn gpu() -> (String, u64) {
    let Ok(class) =
        RegKey::predef(HKEY_LOCAL_MACHINE).open_subkey_with_flags(DISPLAY_CLASS, KEY_READ)
    else {
        return ("Unknown GPU".into(), 0);
    };
    let mut best: Option<(String, u64, u8)> = None;
    for name in class.enum_keys().flatten() {
        if name.len() != 4 || !name.chars().all(|c| c.is_ascii_digit()) {
            continue;
        }
        let Ok(key) = class.open_subkey_with_flags(&name, KEY_READ) else {
            continue;
        };
        let Ok(desc) = key.get_value::<String, _>("DriverDesc") else {
            continue;
        };
        let lower = desc.to_ascii_lowercase();
        if is_virtual_adapter(&lower) {
            continue;
        }
        let mem = adapter_memory(&key);
        let rank = if lower.contains("nvidia") || lower.contains("geforce") || lower.contains("rtx")
        {
            4
        } else if lower.contains("radeon rx") || lower.contains("radeon pro") {
            3
        } else if lower.contains("intel") && lower.contains("arc") {
            3
        } else if lower.contains("amd") || lower.contains("radeon") {
            2
        } else {
            1
        };
        let replace = match &best {
            None => true,
            Some((_, best_mem, best_rank)) => {
                (mem > *best_mem) || (mem == *best_mem && rank > *best_rank)
            }
        };
        if replace {
            best = Some((desc, mem, rank));
        }
    }
    best.map(|(n, m, _)| (n, m))
        .unwrap_or_else(|| ("Unknown GPU".into(), 0))
}

pub fn classify_gpu_arch(name: &str, vendor: &str) -> &'static str {
    let l = name.to_ascii_lowercase();
    match vendor {
        "nvidia" => {
            if l.contains("5090")
                || l.contains("5080")
                || l.contains("5070")
                || l.contains("5060")
                || l.contains("5050")
                || l.contains("rtx 50")
                || l.contains("blackwell")
            {
                "blackwell"
            } else if l.contains("4090")
                || l.contains("4080")
                || l.contains("4070")
                || l.contains("4060")
                || l.contains("4050")
                || l.contains("rtx 40")
                || l.contains("ada")
            {
                "ada"
            } else if l.contains("3090")
                || l.contains("3080")
                || l.contains("3070")
                || l.contains("3060")
                || l.contains("3050")
                || l.contains("rtx 30")
                || l.contains("ampere")
            {
                "ampere"
            } else if l.contains("2080")
                || l.contains("2070")
                || l.contains("2060")
                || l.contains("1660")
                || l.contains("1650")
                || l.contains("rtx 20")
                || l.contains("gtx 16")
                || l.contains("turing")
            {
                "turing"
            } else {
                "nvidia"
            }
        }
        "amd" => {
            if l.contains("9070") || l.contains("9060") || l.contains("rx 90") {
                "rdna4"
            } else if l.contains("7900")
                || l.contains("7800")
                || l.contains("7700")
                || l.contains("7600")
                || l.contains("rx 7")
                || l.contains("890m")
                || l.contains("780m")
            {
                "rdna3"
            } else if l.contains("6950")
                || l.contains("6900")
                || l.contains("6800")
                || l.contains("6750")
                || l.contains("6700")
                || l.contains("6650")
                || l.contains("6600")
                || l.contains("6500")
                || l.contains("rx 6")
                || l.contains("680m")
            {
                "rdna2"
            } else {
                "amd"
            }
        }
        "intel" => {
            if l.contains("arc b")
                || l.contains("arc(tm) b")
                || l.contains("b580")
                || l.contains("b570")
                || l.contains("battlemage")
            {
                "battlemage"
            } else if l.contains("arc a") || l.contains("arc") {
                "alchemist"
            } else {
                "intel"
            }
        }
        _ => "unknown",
    }
}

fn ram_stats() -> (u64, u64) {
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
    if unsafe { GlobalMemoryStatusEx(&mut s) } != 0 {
        (s.total_phys, s.avail_phys)
    } else {
        (0, 0)
    }
}

fn os_name() -> String {
    let Ok(k) =
        RegKey::predef(HKEY_LOCAL_MACHINE).open_subkey(r"SOFTWARE\Microsoft\Windows NT\CurrentVersion")
    else {
        return "Windows".into();
    };
    let mut product: String = k
        .get_value("ProductName")
        .unwrap_or_else(|_| "Windows".into());
    let build: u32 = k
        .get_value::<String, _>("CurrentBuild")
        .ok()
        .and_then(|b| b.trim().parse().ok())
        .unwrap_or(0);
    if build >= 22000 {
        product = product.replace("Windows 10", "Windows 11");
    }
    match k.get_value::<String, _>("DisplayVersion") {
        Ok(v) if !v.is_empty() => format!("{product} {v}"),
        _ => product,
    }
}

fn round2(v: f64) -> f64 {
    (v * 100.0).round() / 100.0
}

fn round1(v: f64) -> f64 {
    (v * 10.0).round() / 10.0
}

pub fn detect() -> Hardware {
    let (gpu, vram) = gpu();
    let lower = gpu.to_ascii_lowercase();
    let gpu_vendor = if lower.contains("nvidia")
        || lower.contains("geforce")
        || lower.contains("rtx")
        || lower.contains("gtx")
    {
        "nvidia"
    } else if lower.contains("amd") || lower.contains("radeon") {
        "amd"
    } else if lower.contains("intel") || lower.contains("arc") {
        "intel"
    } else {
        "other"
    };
    let gpu_arch = classify_gpu_arch(&gpu, gpu_vendor);
    let vram_gb = round1(vram as f64 / GIB);
    // Windows WDDM reserves roughly 12-15% of dedicated VRAM for desktop composition.
    let usable_vram_gb = if vram > 0 {
        round2((vram as f64 / GIB) * 0.86)
    } else {
        0.0
    };
    let (total_ram, avail_ram) = ram_stats();
    let ram_gb = (total_ram as f64 / GIB).round();
    let free_ram_gb = round1(avail_ram as f64 / GIB);

    let (recommended, reason) = if vram_gb > 0.0 && vram_gb < 5.5 {
        (
            "low",
            format!("{vram_gb} GB VRAM: 720p trimmed textures, shadows, and RT to stay inside memory budget."),
        )
    } else if vram_gb <= 6.5 {
        (
            "lockdown1080",
            format!("{vram_gb} GB VRAM ({gpu_arch}): 1080p Smart Trim (<5.5 GB lockdown + HD player face) or 936p Balanced."),
        )
    } else if vram_gb < 9.5 || ram_gb < 16.0 {
        (
            "balanced",
            format!("{vram_gb} GB VRAM / {ram_gb} GB RAM: 936p-1080p Balanced with full draw distance."),
        )
    } else {
        (
            "high",
            format!("{vram_gb} GB VRAM: headroom for High quality at 1080p or 1440p."),
        )
    };

    Hardware {
        cpu: cpu_name(),
        cpu_threads: std::thread::available_parallelism()
            .map(|n| n.get())
            .unwrap_or(0),
        gpu,
        gpu_vendor: gpu_vendor.into(),
        gpu_arch: gpu_arch.into(),
        vram_bytes: vram,
        vram_gb,
        usable_vram_gb,
        ram_gb,
        free_ram_gb,
        os: os_name(),
        recommended: recommended.into(),
        reason,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn classifies_gpu_architectures() {
        assert_eq!(classify_gpu_arch("NVIDIA GeForce RTX 3060 Laptop GPU", "nvidia"), "ampere");
        assert_eq!(classify_gpu_arch("NVIDIA GeForce RTX 4070 SUPER", "nvidia"), "ada");
        assert_eq!(classify_gpu_arch("NVIDIA GeForce RTX 5080", "nvidia"), "blackwell");
        assert_eq!(classify_gpu_arch("NVIDIA GeForce RTX 2060", "nvidia"), "turing");
        assert_eq!(classify_gpu_arch("AMD Radeon RX 7800 XT", "amd"), "rdna3");
        assert_eq!(classify_gpu_arch("AMD Radeon RX 9070 XT", "amd"), "rdna4");
        assert_eq!(classify_gpu_arch("Intel(R) Arc(TM) B580 Graphics", "intel"), "battlemage");
    }
}
