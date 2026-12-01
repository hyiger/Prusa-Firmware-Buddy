#include <catch2/catch_test_macros.hpp>

#include <feature/quiet_hours/quiet_hours.hpp>

using quiet_hours::is_quiet_hour;

TEST_CASE("quiet_hours: within one day", "[quiet_hours]") {
    CHECK_FALSE(is_quiet_hour(8, 9, 17));
    CHECK(is_quiet_hour(9, 9, 17));
    CHECK(is_quiet_hour(16, 9, 17));
    CHECK_FALSE(is_quiet_hour(17, 9, 17));
    CHECK_FALSE(is_quiet_hour(0, 9, 17));
    CHECK_FALSE(is_quiet_hour(23, 9, 17));
}

TEST_CASE("quiet_hours: over midnight", "[quiet_hours]") {
    CHECK_FALSE(is_quiet_hour(21, 22, 7));
    CHECK(is_quiet_hour(22, 22, 7));
    CHECK(is_quiet_hour(23, 22, 7));
    CHECK(is_quiet_hour(0, 22, 7));
    CHECK(is_quiet_hour(6, 22, 7));
    CHECK_FALSE(is_quiet_hour(7, 22, 7));
    CHECK_FALSE(is_quiet_hour(12, 22, 7));
}

TEST_CASE("quiet_hours: starting and ending with the same hour", "[quiet_hours]") {
    for (uint8_t hour = 0; hour < 24; hour++) {
        CHECK_FALSE(is_quiet_hour(hour, 8, 8));
    }
}

TEST_CASE("quiet_hours: until midnight", "[quiet_hours]") {
    CHECK(is_quiet_hour(23, 20, 0));
    CHECK_FALSE(is_quiet_hour(0, 20, 0));
    CHECK_FALSE(is_quiet_hour(19, 20, 0));
}
