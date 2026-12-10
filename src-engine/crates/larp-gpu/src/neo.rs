//! Ported zero-cache-rebuild performance switches from LarpCity Neo.

use std::sync::OnceLock;

pub(crate) mod card;

/// Whether a switch's value turns it on: `1`, `on`, `true`, or `yes` (trimmed).
pub(crate) fn asked_on(value: Option<&str>) -> bool {
    value
        .map(str::trim)
        .is_some_and(|v| v == "1" || v.eq_ignore_ascii_case("on") || v.eq_ignore_ascii_case("true") || v.eq_ignore_ascii_case("yes"))
}

/// Parses a non-negative integer number of MiB.
pub(crate) fn mib(value: Option<&str>) -> Option<u64> {
    value.map(str::trim).and_then(|v| v.parse::<u64>().ok())
}

/// Reads an opt-in boolean environment variable once and logs its state.
pub(crate) fn opt_in(cell: &OnceLock<bool>, var: &'static str, what: &'static str) -> bool {
    *cell.get_or_init(|| {
        let on = asked_on(std::env::var(var).ok().as_deref());
        tracing::info!(on, "neo: {what} ({var}, off by default)");
        on
    })
}

static RECORD_PRIORITY: OnceLock<u8> = OnceLock::new();

fn record_priority_mode(value: Option<&str>) -> u8 {
    match value.map(str::trim) {
        Some(v) if v == "1" || v.eq_ignore_ascii_case("on") => 1,
        Some(v) if v.eq_ignore_ascii_case("ab") => 2,
        _ => 0,
    }
}

/// `LARP_OPT_RECORD_PRIORITY` (opt-in, upstream #3751): `1`/`on` raises the
/// title's command-list recording threads to `THREAD_PRIORITY_HIGHEST`;
/// `ab` alternates each 5s report line; unset/`0` leaves priorities untouched.
pub(crate) fn opt_record_priority() -> u8 {
    *RECORD_PRIORITY.get_or_init(|| {
        let mode = record_priority_mode(std::env::var("LARP_OPT_RECORD_PRIORITY").ok().as_deref());
        tracing::info!(mode, "perf: title recording threads at HIGHEST priority (LARP_OPT_RECORD_PRIORITY)");
        mode
    })
}

pub(crate) fn record_priority_if_read() -> u8 {
    RECORD_PRIORITY.get().copied().unwrap_or(0)
}
