#include "print_time_correction.hpp"

#include <algorithm>
#include <cmath>

namespace buddy {

void PrintTimeCorrection::reset() {
    *this = {};
}

void PrintTimeCorrection::on_slicer_estimate(uint32_t remaining_s, uint32_t elapsed_s, uint16_t print_speed) {
    if (has_last_ && remaining_s == last_remaining_s_) {
        return;
    }

    const bool can_learn = has_last_ && remaining_s < last_remaining_s_ && elapsed_s > last_elapsed_s_ && print_speed > 0;
    if (can_learn) {
        // What the slicer thought the stretch since its last estimate would take, at the speed the print goes at
        const float estimated_s = static_cast<float>(last_remaining_s_ - remaining_s) * 100 / print_speed;
        const float actual_s = elapsed_s - last_elapsed_s_;
        const float ratio = actual_s / estimated_s;

        if (ratio <= max_pace_ratio && ratio >= 1 / max_pace_ratio) {
            pace_ += (ratio - pace_) * std::min(estimated_s / learning_time_s, 1.f);
            learned_s_ += estimated_s;
        }
    }

    last_remaining_s_ = remaining_s;
    last_elapsed_s_ = elapsed_s;
    has_last_ = true;
}

float PrintTimeCorrection::factor() const {
    // The less there was to learn from, the less the pace is trusted
    const float confidence = std::min(learned_s_ / full_confidence_s, 1.f);
    return 1 + (pace_ - 1) * confidence;
}

uint32_t PrintTimeCorrection::correct(uint32_t remaining_s) const {
    return static_cast<uint32_t>(std::lround(remaining_s * factor()));
}

} // namespace buddy
