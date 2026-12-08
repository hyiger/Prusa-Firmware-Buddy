#pragma once

#include <cstdint>

/// Whether a metric last recorded at `last_us` may be recorded again at `now_us`.
///
/// Both are readings of the wrapping 32-bit microsecond tick counter.
/// The elapsed time is unsigned, so a metric that has not been recorded for
/// longer than half the counter period (about 36 minutes), or not since boot,
/// is due. Only an elapsed time just past a whole counter period (about
/// 72 minutes) is misread as short, holding the metric back once by at most
/// `min_interval_ms`.
constexpr bool metric_interval_elapsed(uint32_t now_us, uint32_t last_us, uint16_t min_interval_ms) {
    return static_cast<uint32_t>(now_us - last_us) >= static_cast<uint32_t>(min_interval_ms) * 1000;
}
