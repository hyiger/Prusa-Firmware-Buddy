/// @file
#pragma once

#include <cstdint>

namespace buddy {

/// Counts the layers of a print from the heights it extrudes at, and tells when a pause
/// that was requested for a layer or a height is due.
///
/// A layer is counted when the print extrudes above everything it has extruded so far.
/// Heights printed out of order (objects printed one after another, a wipe tower without
/// sparse layers) therefore do not count again.
///
/// Not thread-safe, to be used from the Marlin task only.
class LayerTracker {

public:
    /// Trivially copyable, so that it can be stored through a power panic
    struct State {
        /// Height of the current layer [mm]
        float layer_z = 0;

        /// Distance between the current layer and the one below it [mm]
        float layer_step = 0;

        /// Pause before the first layer at or above this height [mm], 0 = no such pause
        float pause_at_z = 0;

        /// Number of the current layer, counted from 1. 0 = nothing printed yet
        uint16_t layer = 0;

        /// Pause before this layer starts, 0 = no such pause.
        /// A layer that has already started means the next one.
        uint16_t pause_at_layer = 0;
    };

    /// Layers closer to each other than this are considered to be one layer [mm]
    static constexpr float min_layer_step = 0.03f;

public:
    const State &state() const {
        return state_;
    }

    void set_state(const State &set) {
        state_ = set;
    }

    /// Forgets the layers and the requested pauses - a new print starts
    void reset() {
        state_ = {};
    }

    void set_pause_at_layer(uint16_t layer) {
        state_.pause_at_layer = layer;
    }

    void set_pause_at_z(float z) {
        state_.pause_at_z = z;
    }

    /// Drops the requested pauses
    void clear_pauses() {
        state_.pause_at_layer = 0;
        state_.pause_at_z = 0;
    }

    /// \returns whether an extrusion from the height \p z_start to \p z_end would start a layer
    bool starts_layer(float z_start, float z_end) const;

    /// \returns whether a pause is due before an extrusion from the height \p z_start to \p z_end
    bool is_pause_due(float z_start, float z_end) const;

    /// Records an extrusion from the height \p z_start to \p z_end
    void on_extrusion(float z_start, float z_end);

private:
    State state_;
};

LayerTracker &layer_tracker();

} // namespace buddy
