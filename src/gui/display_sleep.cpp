#include "display_sleep.hpp"

#include <config_store/store_instance.hpp>
#include <hw_configuration.hpp>
#include <ili9488.hpp>
#include <leds/led_manager.hpp>
#include <timing.h>

#include <option/has_quiet_hours.h>
#if HAS_QUIET_HOURS()
    #include <feature/quiet_hours/quiet_hours.hpp>
#endif

namespace display_sleep {

namespace {

    /// How long the display stays on in the quiet hours, whatever the setting is
    [[maybe_unused]] constexpr uint32_t quiet_hours_timeout_ms = 60'000;

    bool sleeping = false;
    uint32_t last_activity_ms = 0;

    /// The click that woke the display up is being ignored until the knob is released
    bool ignoring_click = false;

    /// \returns how long after the last activity the display goes to sleep, 0 = never
    uint32_t timeout_ms() {
        uint32_t result = config_store().display_sleep_timeout_min.get() * 60'000;
#if HAS_QUIET_HOURS()
        if (quiet_hours::is_active() && (result == 0 || result > quiet_hours_timeout_ms)) {
            result = quiet_hours_timeout_ms;
        }
#endif
        return result;
    }

    void set_sleeping(bool set) {
        if (sleeping == set) {
            return;
        }
        sleeping = set;

        // Which of the two the backlight listens to depends on the revision of the display
        leds::LEDManager::instance().set_lcd_brightness(set ? 0 : 100);
        if (buddy::hw::Configuration::Instance().has_display_backlight_control()) {
            ili9488_brightness_set(set ? 0 : 0xFF);
        }
    }

} // namespace

bool on_input() {
    last_activity_ms = ticks_ms();

    if (!sleeping) {
        return false;
    }
    set_sleeping(false);
    return true;
}

bool on_knob_button(BtnState_t state) {
    if (on_input()) {
        ignoring_click = true;
    }
    if (!ignoring_click) {
        return false;
    }

    if (state == BtnState_t::Released || state == BtnState_t::HeldAndReleased) {
        ignoring_click = false;
    }
    return true;
}

void wake() {
    last_activity_ms = ticks_ms();
    set_sleeping(false);
}

void loop() {
    const uint32_t timeout = timeout_ms();
    if (timeout == 0) {
        set_sleeping(false);

    } else if (!sleeping && ticks_diff(ticks_ms(), last_activity_ms) >= static_cast<int32_t>(timeout)) {
        set_sleeping(true);

    } else if (sleeping && buddy::hw::Configuration::Instance().has_display_backlight_control() && ili9488_brightness_get() != 0) {
        // The display was initialized anew, which turns its backlight on
        ili9488_brightness_set(0);
    }
}

} // namespace display_sleep
