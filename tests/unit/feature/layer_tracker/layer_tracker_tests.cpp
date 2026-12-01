#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <feature/layer_tracker/layer_tracker.hpp>

using buddy::LayerTracker;
using Catch::Approx;

namespace {

/// Prints a flat layer at the height \p z
void print_layer(LayerTracker &tracker, float z) {
    for (int i = 0; i < 3; i++) {
        tracker.on_extrusion(z, z);
    }
}

} // namespace

TEST_CASE("LayerTracker: counts flat layers", "[layer_tracker]") {
    LayerTracker tracker;
    CHECK(tracker.state().layer == 0);

    print_layer(tracker, 0.2f);
    CHECK(tracker.state().layer == 1);
    CHECK(tracker.state().layer_z == Approx(0.2f));

    print_layer(tracker, 0.4f);
    print_layer(tracker, 0.55f);
    CHECK(tracker.state().layer == 3);
    CHECK(tracker.state().layer_z == Approx(0.55f));
    CHECK(tracker.state().layer_step == Approx(0.15f));

    tracker.reset();
    CHECK(tracker.state().layer == 0);
}

TEST_CASE("LayerTracker: heights printed out of order do not count", "[layer_tracker]") {
    LayerTracker tracker;
    print_layer(tracker, 0.2f);
    print_layer(tracker, 0.4f);
    print_layer(tracker, 0.6f);

    // Wipe tower without sparse layers, or the next object of a sequential print
    print_layer(tracker, 0.2f);
    print_layer(tracker, 0.4f);
    CHECK(tracker.state().layer == 3);

    print_layer(tracker, 0.8f);
    CHECK(tracker.state().layer == 4);
}

TEST_CASE("LayerTracker: a spiral counts a layer per layer height", "[layer_tracker]") {
    LayerTracker tracker;
    print_layer(tracker, 0.2f);
    print_layer(tracker, 0.4f);
    REQUIRE(tracker.state().layer == 2);

    // 100 segments per revolution, each climbing 0.002 mm, 5 revolutions
    float z = 0.4f;
    for (int i = 0; i < 500; i++) {
        tracker.on_extrusion(z, z + 0.002f);
        z += 0.002f;
    }
    CHECK(tracker.state().layer == 7);

    // Flat layers on top of the spiral are counted the usual way again
    print_layer(tracker, z + 0.1f);
    CHECK(tracker.state().layer == 8);
}

TEST_CASE("LayerTracker: pause at layer", "[layer_tracker]") {
    LayerTracker tracker;
    print_layer(tracker, 0.2f);
    tracker.set_pause_at_layer(3);

    CHECK_FALSE(tracker.is_pause_due(0.2f, 0.2f));
    CHECK_FALSE(tracker.is_pause_due(0.4f, 0.4f));
    print_layer(tracker, 0.4f);

    CHECK_FALSE(tracker.is_pause_due(0.4f, 0.4f));
    CHECK(tracker.is_pause_due(0.6f, 0.6f));

    // The check itself changes nothing
    CHECK(tracker.state().layer == 2);
    CHECK(tracker.is_pause_due(0.6f, 0.6f));

    tracker.clear_pauses();
    CHECK_FALSE(tracker.is_pause_due(0.6f, 0.6f));

    SECTION("a layer that has started already means the next one") {
        tracker.set_pause_at_layer(1);
        CHECK_FALSE(tracker.is_pause_due(0.4f, 0.4f));
        CHECK(tracker.is_pause_due(0.6f, 0.6f));
    }
}

TEST_CASE("LayerTracker: pause at height", "[layer_tracker]") {
    LayerTracker tracker;
    tracker.set_pause_at_z(0.5f);

    CHECK_FALSE(tracker.is_pause_due(0.2f, 0.2f));
    print_layer(tracker, 0.2f);
    CHECK_FALSE(tracker.is_pause_due(0.4f, 0.4f));
    print_layer(tracker, 0.4f);
    CHECK(tracker.is_pause_due(0.6f, 0.6f));

    SECTION("a layer exactly at the height pauses") {
        tracker.set_pause_at_z(0.6f);
        CHECK(tracker.is_pause_due(0.6f, 0.6f));
    }

    SECTION("a height that is printed already means the next layer") {
        tracker.set_pause_at_z(0.1f);
        CHECK_FALSE(tracker.is_pause_due(0.4f, 0.4f));
        CHECK(tracker.is_pause_due(0.6f, 0.6f));
    }
}
