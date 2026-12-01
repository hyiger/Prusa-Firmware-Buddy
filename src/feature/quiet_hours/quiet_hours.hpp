/// @file
#pragma once

#include <cstdint>

/// Hours of the day during which the printer keeps quiet and dark:
/// sounds are played the way the silent sound mode plays them, and lights are dimmed.
namespace quiet_hours {

/// \returns whether \p hour of the day is within the quiet hours that start with \p start_hour and end before \p end_hour.
/// The quiet hours can go over midnight. They are empty when they start and end with the same hour.
constexpr bool is_quiet_hour(uint8_t hour, uint8_t start_hour, uint8_t end_hour) {
    if (start_hour <= end_hour) {
        return hour >= start_hour && hour < end_hour;
    } else {
        return hour >= start_hour || hour < end_hour;
    }
}

/// \returns whether it is quiet hours now, as of the last \p update.
/// Can be called from any task and from interrupts.
bool is_active();

/// Finds out whether it is quiet hours now. It never is while the printer does not know the time.
void update();

} // namespace quiet_hours
