#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <feature/print_time_correction/print_time_correction.hpp>

using buddy::PrintTimeCorrection;
using Catch::Approx;

namespace {

/// Runs a print whose slicer estimate goes down by a minute at a time, while \p real_minute_s really go by.
/// \returns the time spent printing at the end [s]
uint32_t run_print(PrintTimeCorrection &correction, uint32_t &remaining_s, uint32_t elapsed_s, int minutes, float real_minute_s, uint16_t print_speed = 100) {
    float elapsed = elapsed_s;
    for (int i = 0; i < minutes; i++) {
        remaining_s -= 60;
        elapsed += real_minute_s;
        correction.on_slicer_estimate(remaining_s, static_cast<uint32_t>(elapsed), print_speed);
    }
    return static_cast<uint32_t>(elapsed);
}

} // namespace

TEST_CASE("PrintTimeCorrection: nothing is corrected before anything is learned", "[print_time_correction]") {
    PrintTimeCorrection correction;
    CHECK(correction.correct(3600) == 3600);

    correction.on_slicer_estimate(7200, 0, 100);
    CHECK(correction.correct(7200) == 7200);
}

TEST_CASE("PrintTimeCorrection: a print that goes as estimated is left alone", "[print_time_correction]") {
    PrintTimeCorrection correction;
    uint32_t remaining_s = 7200;
    correction.on_slicer_estimate(remaining_s, 0, 100);
    run_print(correction, remaining_s, 0, 60, 60);

    CHECK(correction.factor() == Approx(1).margin(0.01));
    CHECK(correction.correct(remaining_s) == Approx(remaining_s).margin(40));
}

TEST_CASE("PrintTimeCorrection: a slower print gets more time", "[print_time_correction]") {
    PrintTimeCorrection correction;
    uint32_t remaining_s = 4 * 3600;
    correction.on_slicer_estimate(remaining_s, 0, 100);

    // The correction comes in gradually
    uint32_t elapsed_s = run_print(correction, remaining_s, 0, 5, 75);
    CHECK(correction.factor() > 1);
    CHECK(correction.factor() < 1.2f);

    elapsed_s = run_print(correction, remaining_s, elapsed_s, 90, 75);
    CHECK(correction.factor() == Approx(1.25).margin(0.02));
    CHECK(correction.correct(3600) == Approx(4500).margin(80));

    SECTION("and less again once it catches up") {
        run_print(correction, remaining_s, elapsed_s, 90, 60);
        CHECK(correction.factor() == Approx(1).margin(0.02));
    }
}

TEST_CASE("PrintTimeCorrection: a faster print gets less time", "[print_time_correction]") {
    PrintTimeCorrection correction;
    uint32_t remaining_s = 4 * 3600;
    correction.on_slicer_estimate(remaining_s, 0, 100);
    run_print(correction, remaining_s, 0, 90, 48);

    CHECK(correction.factor() == Approx(0.8).margin(0.02));
}

TEST_CASE("PrintTimeCorrection: the print speed is not learned as a pace", "[print_time_correction]") {
    // The remaining time is scaled by the print speed already, the correction must not do it for the second time
    PrintTimeCorrection correction;
    uint32_t remaining_s = 4 * 3600;
    correction.on_slicer_estimate(remaining_s, 0, 200);
    run_print(correction, remaining_s, 0, 90, 30, 200);

    CHECK(correction.factor() == Approx(1).margin(0.01));
}

TEST_CASE("PrintTimeCorrection: waits are not learned from", "[print_time_correction]") {
    PrintTimeCorrection correction;
    uint32_t remaining_s = 4 * 3600;
    correction.on_slicer_estimate(remaining_s, 0, 100);

    SECTION("heating up at the start") {
        // Ten minutes go by before the estimate goes down for the first time
        remaining_s -= 60;
        correction.on_slicer_estimate(remaining_s, 600, 100);
        CHECK(correction.factor() == Approx(1));

        run_print(correction, remaining_s, 600, 60, 60);
        CHECK(correction.factor() == Approx(1).margin(0.01));
    }

    SECTION("a filament change in the middle") {
        uint32_t elapsed_s = run_print(correction, remaining_s, 0, 30, 60);
        remaining_s -= 60;
        elapsed_s += 900;
        correction.on_slicer_estimate(remaining_s, elapsed_s, 100);
        run_print(correction, remaining_s, elapsed_s, 30, 60);
        CHECK(correction.factor() == Approx(1).margin(0.01));
    }
}

TEST_CASE("PrintTimeCorrection: estimates that do not go down are not learned from", "[print_time_correction]") {
    PrintTimeCorrection correction;
    uint32_t remaining_s = 3600;
    correction.on_slicer_estimate(remaining_s, 0, 100);
    uint32_t elapsed_s = run_print(correction, remaining_s, 0, 20, 60);
    const float factor = correction.factor();

    SECTION("the same estimate again") {
        correction.on_slicer_estimate(remaining_s, elapsed_s + 500, 100);
        correction.on_slicer_estimate(remaining_s, elapsed_s + 1000, 100);
        CHECK(correction.factor() == Approx(factor));
    }

    SECTION("an estimate that goes up") {
        // Switching between the normal and the stealth mode estimates does that
        correction.on_slicer_estimate(remaining_s + 1200, elapsed_s + 10, 100);
        CHECK(correction.factor() == Approx(factor));
    }

    SECTION("a new print") {
        correction.reset();
        CHECK(correction.factor() == Approx(1));
        CHECK(correction.correct(1234) == 1234);
    }
}
