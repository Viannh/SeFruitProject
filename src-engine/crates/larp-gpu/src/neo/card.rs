//! LarpCity Neo: VRAM reservation (`IDXGIAdapter3::SetVideoMemoryReservation`)
//! and immediate kept-mip trimming when VRAM use exceeds the target.

use std::sync::OnceLock;
use std::sync::atomic::{AtomicU64, Ordering::Relaxed};

use windows::Win32::Graphics::Dxgi::{
    CreateDXGIFactory2, DXGI_CREATE_FACTORY_FLAGS, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, DXGI_QUERY_VIDEO_MEMORY_INFO,
    IDXGIAdapter3, IDXGIFactory4,
};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Reserve {
    Off,
    Target,
    Bytes(u64),
}

fn parse_reserve(value: Option<&str>) -> Reserve {
    match value.map(str::trim) {
        Some(v) if super::asked_on(Some(v)) => Reserve::Target,
        Some(v) => match super::mib(Some(v)) {
            Some(mb) if mb > 1 => Reserve::Bytes(mb << 20),
            _ => Reserve::Off,
        },
        None => Reserve::Off,
    }
}

fn reserve() -> Reserve {
    static ASKED: OnceLock<Reserve> = OnceLock::new();
    *ASKED.get_or_init(|| {
        let asked = parse_reserve(std::env::var("LARP_NEO_CARD_RESERVE").ok().as_deref());
        tracing::info!(
            on = asked != Reserve::Off,
            "neo: the layer reserves its share of the card's memory with the system (LARP_NEO_CARD_RESERVE, off unless 1 or a number of MB)"
        );
        asked
    })
}

fn reserve_bytes(asked: Reserve, target: u64, available: u64) -> u64 {
    match asked {
        Reserve::Off => 0,
        Reserve::Target => target.min(available),
        Reserve::Bytes(b) => b.min(available),
    }
}

fn sets_again(budget_at_last: u64, budget: u64) -> bool {
    budget_at_last == 0 || budget_at_last.abs_diff(budget) >= (256 << 20)
}

struct Adapter(Option<IDXGIAdapter3>);
// SAFETY: DXGI adapters are free-threaded.
unsafe impl Send for Adapter {}
// SAFETY: as above.
unsafe impl Sync for Adapter {}

fn adapter(host: &crate::host::Host) -> Option<&'static IDXGIAdapter3> {
    static ADAPTER: OnceLock<Adapter> = OnceLock::new();
    ADAPTER
        .get_or_init(|| {
            // SAFETY: plain DXGI factory query and adapter lookup.
            let found = unsafe {
                (|| -> windows::core::Result<IDXGIAdapter3> {
                    CreateDXGIFactory2::<IDXGIFactory4>(DXGI_CREATE_FACTORY_FLAGS(0))?
                        .EnumAdapterByLuid(host.device.GetAdapterLuid())
                })()
            };
            Adapter(found.inspect_err(|e| tracing::warn!(error = %e, "neo card memory: no adapter to reserve with")).ok())
        })
        .0
        .as_ref()
}

static RESERVED_AT: AtomicU64 = AtomicU64::new(0);

pub(crate) fn looked(host: &crate::host::Host, system_budget: u64, target: u64) {
    let asked = reserve();
    if asked == Reserve::Off || !sets_again(RESERVED_AT.load(Relaxed), system_budget) {
        return;
    }
    RESERVED_AT.store(system_budget.max(1), Relaxed);
    let Some(adapter) = adapter(host) else { return };
    let mut info = DXGI_QUERY_VIDEO_MEMORY_INFO::default();
    // SAFETY: plain DXGI memory info query.
    if unsafe { adapter.QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &mut info) }.is_err() {
        return;
    }
    let bytes = reserve_bytes(asked, target, info.AvailableForReservation.max(info.CurrentReservation));
    // SAFETY: plain DXGI reservation call on live adapter.
    let set = unsafe { adapter.SetVideoMemoryReservation(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, bytes) };
    let mut after = DXGI_QUERY_VIDEO_MEMORY_INFO::default();
    // SAFETY: as above.
    let _ = unsafe { adapter.QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &mut after) };
    tracing::info!(
        asked_mb = bytes >> 20,
        ok = set.is_ok(),
        could_be_reserved_mb = info.AvailableForReservation >> 20,
        reserved_before_mb = info.CurrentReservation >> 20,
        reserved_now_mb = after.CurrentReservation >> 20,
        budget_before_mb = info.Budget >> 20,
        budget_now_mb = after.Budget >> 20,
        "neo card memory: reservation set with the system (LARP_NEO_CARD_RESERVE)"
    );
}

fn trim_on() -> bool {
    static ON: OnceLock<bool> = OnceLock::new();
    super::opt_in(&ON, "LARP_NEO_CARD_TRIM", "no streamed texture is kept for later while the card's use is over the target")
}

static TRIMMED: AtomicU64 = AtomicU64::new(0);

pub(crate) fn kept_limit(limit: u64, used: u64, target: u64) -> u64 {
    if used <= target || limit == 0 || !trim_on() {
        return limit;
    }
    let n = TRIMMED.fetch_add(1, Relaxed) + 1;
    if n == 1 || n.is_power_of_two() {
        tracing::info!(
            used_mb = used >> 20,
            target_mb = target >> 20,
            nth = n,
            "neo card memory: the use is over the target, no streamed texture is kept for later (LARP_NEO_CARD_TRIM; said at each power of two)"
        );
    }
    0
}
