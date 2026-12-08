#include <catch2/catch_test_macros.hpp>

#include <metric_interval.hpp>

namespace {
constexpr uint32_t half_period_us = uint32_t(1) << 31;
}

TEST_CASE("metric interval: unthrottled metric is always due", "[metric]") {
    CHECK(metric_interval_elapsed(0, 0, 0));
    CHECK(metric_interval_elapsed(5, 10, 0));
}

TEST_CASE("metric interval: throttles within the interval", "[metric]") {
    CHECK_FALSE(metric_interval_elapsed(1'000'000 + 999'999, 1'000'000, 1000));
    CHECK(metric_interval_elapsed(1'000'000 + 1'000'000, 1'000'000, 1000));
}

TEST_CASE("metric interval: throttles across a counter wrap", "[metric]") {
    const uint32_t last = UINT32_MAX - 100;
    CHECK_FALSE(metric_interval_elapsed(last + 500'000, last, 1000));
    CHECK(metric_interval_elapsed(last + 1'000'000, last, 1000));
}

TEST_CASE("metric interval: metric never recorded is due late after boot", "[metric]") {
    // A metric enabled after boot has never been recorded, so it still
    // holds the initial timestamp of zero.
    CHECK(metric_interval_elapsed(half_period_us, 0, 2023));
    CHECK(metric_interval_elapsed(UINT32_MAX, 0, 2023));
}

TEST_CASE("metric interval: metric idle for over half the period is due", "[metric]") {
    const uint32_t last = 123'456;
    CHECK(metric_interval_elapsed(last + half_period_us + 1, last, 1000));
}
