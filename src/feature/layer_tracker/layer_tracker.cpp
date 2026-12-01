#include "layer_tracker.hpp"

namespace buddy {

namespace {

    /// Tolerance of height comparisons [mm]
    constexpr float z_epsilon = 0.001f;

} // namespace

LayerTracker &layer_tracker() {
    static LayerTracker instance;
    return instance;
}

bool LayerTracker::starts_layer(float z_start, float z_end) const {
    if (state_.layer == 0) {
        return true;
    }

    // An extrusion that climbs is a spiral (vase mode), which has no layer changes.
    // Count a layer for each climb as high as the last real layer, or every segment of the spiral would be one.
    const bool is_climbing = z_end > z_start + z_epsilon;
    const float step = (is_climbing && state_.layer_step > min_layer_step) ? state_.layer_step : min_layer_step;

    return z_end >= state_.layer_z + step - z_epsilon;
}

bool LayerTracker::is_pause_due(float z_start, float z_end) const {
    if (!starts_layer(z_start, z_end)) {
        return false;
    }

    return (state_.pause_at_layer > 0 && state_.layer + 1 >= state_.pause_at_layer)
        || (state_.pause_at_z > 0 && z_end >= state_.pause_at_z - z_epsilon);
}

void LayerTracker::on_extrusion(float z_start, float z_end) {
    if (!starts_layer(z_start, z_end)) {
        return;
    }

    // A spiral keeps the step of the last real layer, see starts_layer
    if (state_.layer == 0 || z_end <= z_start + z_epsilon) {
        state_.layer_step = z_end - state_.layer_z;
    }
    state_.layer_z = z_end;
    state_.layer++;
}

} // namespace buddy
