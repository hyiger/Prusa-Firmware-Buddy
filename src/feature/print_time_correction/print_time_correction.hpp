/// @file
#pragma once

#include <cstdint>

namespace buddy {

/// Corrects the remaining time of a print by how the print has been keeping up with the slicer's estimate so far.
///
/// The slicer says how much time is left every now and then. Comparing how much its estimate went down
/// between two such moments with the time that really went by tells how much slower (or faster) than
/// the slicer thinks the printer is - because of accelerations the slicer got wrong, tool changes that take longer, ...
///
/// Not thread-safe, to be used from the Marlin task only.
class PrintTimeCorrection {

public:
    /// How much of the slicer's time has to be learned from for the correction to be applied in full [s]
    static constexpr float full_confidence_s = 600;

    /// Slicer's time over which a change of the pace gets mostly learned [s]
    static constexpr float learning_time_s = 900;

    /// A stretch of the print this many times slower or faster than estimated is something the rest of the print says nothing about
    /// (heating up, waiting for the user, a filament change), and is not learned from
    static constexpr float max_pace_ratio = 3;

public:
    /// Forgets what was learned - a new print starts
    void reset();

    /// Tells what the slicer says is left of the print.
    /// To be called at least every time the slicer's estimate changes, calling it more often does not matter.
    /// \param remaining_s the slicer's estimate of the time left, for the print speed of 100 % [s]
    /// \param elapsed_s time spent printing so far, without pauses [s]
    /// \param print_speed print speed [%]
    void on_slicer_estimate(uint32_t remaining_s, uint32_t elapsed_s, uint16_t print_speed);

    /// \returns \p remaining_s corrected by what was learned
    uint32_t correct(uint32_t remaining_s) const;

    /// \returns what times get multiplied by
    float factor() const;

private:
    /// How many times slower than estimated the print goes, as learned so far
    float pace_ = 1;

    /// How much of the slicer's time the pace was learned from [s]
    float learned_s_ = 0;

    uint32_t last_remaining_s_ = 0;
    uint32_t last_elapsed_s_ = 0;
    bool has_last_ = false;
};

} // namespace buddy
