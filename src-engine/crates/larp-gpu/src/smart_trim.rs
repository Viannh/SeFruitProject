//! Automatic 6 GB / tight-VRAM Smart Trim controller and manual 1-button flush.
//!
//! Monitors real WDDM local video memory (`cardmem::figures`: `used` vs `system`
//! budget) once a second inside `host::sweep()`:
//! - **Calm** (`< 85%` of WDDM budget and within cap): leaves default VODKA v0.7.7
//!   timings untouched.
//! - **Guard** (`>= 85%` of WDDM budget or over cap): tightens loose shadow-copy
//!   idle timeout (`10 s -> 1.5 s`), drains all empty card heaps per sweep
//!   (preventing 400+ MB `free_in_layer_heaps` slack), and zeros kept streamed
//!   mip cache.
//! - **Emergency** (`>= 95%` of WDDM budget, 10 s auto-cooldown) or **Manual**
//!   (`F12` or `L1 + R1 + D-Pad Down`, 2 s debounce): immediately flushes all
//!   idle shadow copies, purges kept streamed mips, trims RT live tables, alias
//!   pool layouts, 4 MiB copy slabs, and bind spares, drops all empty card/upload
//!   heaps, and trims detile/pager/working-set/DXCache memory.
//!
//! Controlled by `LARP_SMART_TRIM` (`1`/`on` forces on, `0`/`off` disables;
//! defaults to on when `cardmem::tight_budget()` holds).

use std::ffi::OsStr;
use std::sync::OnceLock;
use std::sync::atomic::{AtomicBool, AtomicU8, AtomicU64, Ordering};

/// Current VRAM pressure tier observed by Smart Trim.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub(crate) enum Tier {
    Calm = 0,
    Guard = 1,
    Emergency = 2,
}

impl Tier {
    fn from_u8(v: u8) -> Self {
        match v {
            1 => Self::Guard,
            2 => Self::Emergency,
            _ => Self::Calm,
        }
    }
}

/// Real WDDM percentage thresholds (`used * 100 / system`).
const GUARD_PCT: u64 = 85;
const EMERGENCY_PCT: u64 = 95;
/// Shadow-copy idle timeout caps under VRAM pressure (normal RAM-only is 10 s).
const GUARD_SHADOW_IDLE_MS: u64 = 1_500;
const EMERGENCY_SHADOW_IDLE_MS: u64 = 400;
/// Minimum interval between automatic emergency flushes so sweeps never thrash.
const AUTO_FLUSH_COOLDOWN_MS: u64 = 10_000;
/// Minimum interval between manual hotkey flushes (debounce).
const MANUAL_FLUSH_DEBOUNCE_MS: u64 = 2_000;

static CURRENT_TIER: AtomicU8 = AtomicU8::new(Tier::Calm as u8);
static MANUAL_REQUESTED: AtomicBool = AtomicBool::new(false);
static LAST_AUTO_FLUSH_MS: AtomicU64 = AtomicU64::new(0);
static LAST_MANUAL_FLUSH_MS: AtomicU64 = AtomicU64::new(0);
static FLUSH_COUNT: AtomicU64 = AtomicU64::new(0);

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Config {
    Auto,
    On,
    Off,
}

fn parse_config(value: Option<&OsStr>) -> Config {
    let Some(s) = value.and_then(OsStr::to_str).map(str::trim) else {
        return Config::Auto;
    };
    if s.is_empty() || s.eq_ignore_ascii_case("auto") {
        Config::Auto
    } else if s == "0"
        || s.eq_ignore_ascii_case("off")
        || s.eq_ignore_ascii_case("false")
        || s.eq_ignore_ascii_case("no")
    {
        Config::Off
    } else {
        Config::On
    }
}

fn config() -> Config {
    static CFG: OnceLock<Config> = OnceLock::new();
    *CFG.get_or_init(|| {
        let cfg = parse_config(std::env::var_os("LARP_SMART_TRIM").as_deref());
        tracing::info!(?cfg, "smart_trim: automatic tight-VRAM trim and F12/L1+R1+Down flush (LARP_SMART_TRIM)");
        cfg
    })
}

pub(crate) fn enabled() -> bool {
    match config() {
        Config::On => true,
        Config::Off => false,
        Config::Auto => crate::cardmem::tight_budget(),
    }
}

/// Classifies real WDDM VRAM pressure from `(used, system_budget, over_budget)`.
pub(crate) fn classify(used: u64, system: u64, over_budget: bool) -> Tier {
    if system == 0 {
        return if over_budget { Tier::Guard } else { Tier::Calm };
    }
    let pct = (u128::from(used) * 100 / u128::from(system)) as u64;
    if pct >= EMERGENCY_PCT {
        Tier::Emergency
    } else if pct >= GUARD_PCT || over_budget {
        Tier::Guard
    } else {
        Tier::Calm
    }
}

/// Current cached pressure tier (updated once a second by [`tick`]).
#[inline]
pub(crate) fn tier() -> Tier {
    Tier::from_u8(CURRENT_TIER.load(Ordering::Relaxed))
}

/// True when Smart Trim is enabled and VRAM is in Guard or Emergency tier.
#[inline]
pub(crate) fn is_guard_or_higher() -> bool {
    enabled() && tier() != Tier::Calm
}

/// Caps `shadow::let_go_idle`'s RAM-based idle timeout when VRAM is tight.
#[inline]
pub(crate) fn shadow_idle_ms(ram_ms: u64) -> u64 {
    if !enabled() {
        return ram_ms;
    }
    match tier() {
        Tier::Calm => ram_ms,
        Tier::Guard => ram_ms.min(GUARD_SHADOW_IDLE_MS),
        Tier::Emergency => ram_ms.min(EMERGENCY_SHADOW_IDLE_MS),
    }
}

/// Whether `heaps::trim_idle_card_spare` should drain every eligible empty heap
/// in one sweep rather than stopping at one heap per second.
#[inline]
pub(crate) fn drain_all_card_heaps() -> bool {
    is_guard_or_higher()
}

/// Queue an immediate manual Smart Trim VRAM flush (triggered by `F12` or
/// `L1 + R1 + D-Pad Down` from `larp-hle`). Runs on the next `host::sweep()`.
pub fn request_manual_flush() {
    MANUAL_REQUESTED.store(true, Ordering::Release);
}

fn cooldown_ready(last: &AtomicU64, now: u64, cooldown_ms: u64) -> bool {
    let prev = last.load(Ordering::Relaxed);
    if prev != 0 && now.saturating_sub(prev) < cooldown_ms {
        return false;
    }
    last.compare_exchange(prev, now.max(1), Ordering::Relaxed, Ordering::Relaxed).is_ok()
}

/// Periodic Smart Trim check called once a second from `host::sweep()`.
pub(crate) fn tick(now: u64) {
    let manual = MANUAL_REQUESTED.swap(false, Ordering::AcqRel);
    let fig = crate::cardmem::figures();
    let active_tier = if enabled() {
        fig.map_or(Tier::Calm, |f| classify(f.used, f.system, f.over_budget()))
    } else {
        Tier::Calm
    };
    let prev = Tier::from_u8(CURRENT_TIER.swap(active_tier as u8, Ordering::Relaxed));
    if prev != active_tier && let Some(f) = fig {
        tracing::info!(
            from = ?prev,
            to = ?active_tier,
            used_mb = f.used >> 20,
            system_budget_mb = f.system >> 20,
            "smart_trim: VRAM pressure tier changed"
        );
    }

    if manual {
        if cooldown_ready(&LAST_MANUAL_FLUSH_MS, now, MANUAL_FLUSH_DEBOUNCE_MS) {
            run_flush("manual", fig);
        }
        return;
    }

    if active_tier == Tier::Emergency && cooldown_ready(&LAST_AUTO_FLUSH_MS, now, AUTO_FLUSH_COOLDOWN_MS) {
        run_flush("auto", fig);
    }
}

fn run_flush(reason: &'static str, fig: Option<crate::cardmem::Figures>) {
    let before = crate::cardmem::fresh_figures().or(fig);
    let (shadows, shadow_bytes) = crate::shadow::let_go_idle_urgent();
    let (mips_cnt, mips_bytes) = crate::mips::purge_kept_now();
    crate::rt::trim_live_tables();
    crate::poolheap::trim_layouts();
    crate::ownedslab::sweep();
    crate::host::trim_idle_bind_spares();
    let (heaps_cnt, heap_bytes) = crate::heaps::trim_all_idle_now();
    crate::detile_gpu::trim_idle();
    crate::pager::reclaim_kept();
    crate::ramtrim::poke();
    crate::drivercache::start();
    let after = crate::cardmem::fresh_figures();
    let n = FLUSH_COUNT.fetch_add(1, Ordering::Relaxed) + 1;
    tracing::info!(
        reason,
        flush_n = n,
        shadows,
        shadows_mb = shadow_bytes >> 20,
        mips = mips_cnt,
        mips_mb = mips_bytes >> 20,
        heaps = heaps_cnt,
        heaps_mb = heap_bytes >> 20,
        vram_before_mb = before.map_or(0, |f| f.used >> 20),
        vram_after_mb = after.map_or(0, |f| f.used >> 20),
        system_budget_mb = after.or(before).map_or(0, |f| f.system >> 20),
        "smart_trim: VRAM flush complete"
    );
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn config_parsing_supports_auto_on_and_off() {
        assert_eq!(parse_config(None), Config::Auto);
        assert_eq!(parse_config(Some(OsStr::new("auto"))), Config::Auto);
        assert_eq!(parse_config(Some(OsStr::new("1"))), Config::On);
        assert_eq!(parse_config(Some(OsStr::new("on"))), Config::On);
        for off in ["0", "off", "OFF", "false", "no", " 0 "] {
            assert_eq!(parse_config(Some(OsStr::new(off))), Config::Off);
        }
    }

    #[test]
    fn pressure_classification_uses_real_wddm_system_budget() {
        const GB: u64 = 1024 << 20;
        let sys = 4811 << 20;
        assert_eq!(classify(3500 << 20, sys, false), Tier::Calm);
        assert_eq!(classify(4100 << 20, sys, false), Tier::Guard);
        assert_eq!(classify(3500 << 20, sys, true), Tier::Guard);
        assert_eq!(classify(4600 << 20, sys, true), Tier::Emergency);
        assert_eq!(classify(5700 << 20, sys, true), Tier::Emergency);
        assert_eq!(classify(4 * GB, 0, false), Tier::Calm);
        assert_eq!(classify(4 * GB, 0, true), Tier::Guard);
    }

    #[test]
    fn cooldown_blocks_rapid_retrigger_and_allows_after_interval() {
        let last = AtomicU64::new(0);
        assert!(cooldown_ready(&last, 5_000, AUTO_FLUSH_COOLDOWN_MS));
        assert!(!cooldown_ready(&last, 10_000, AUTO_FLUSH_COOLDOWN_MS));
        assert!(!cooldown_ready(&last, 14_999, AUTO_FLUSH_COOLDOWN_MS));
        assert!(cooldown_ready(&last, 15_000, AUTO_FLUSH_COOLDOWN_MS));
    }
}
