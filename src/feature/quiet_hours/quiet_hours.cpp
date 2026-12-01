#include "quiet_hours.hpp"

#include <atomic>
#include <ctime>

#include <config_store/store_instance.hpp>
#include <time_tools.hpp>

namespace quiet_hours {

namespace {
    std::atomic<bool> active = false;
} // namespace

bool is_active() {
    return active;
}

void update() {
    bool now_active = false;

    if (config_store().quiet_hours_enabled.get()) {
        if (const time_t now = time_tools::get_local_time(); now != time_tools::invalid_time) {
            struct tm now_tm;
            localtime_r(&now, &now_tm);
            now_active = is_quiet_hour(now_tm.tm_hour, config_store().quiet_hours_start_hour.get(), config_store().quiet_hours_end_hour.get());
        }
    }

    active = now_active;
}

} // namespace quiet_hours
