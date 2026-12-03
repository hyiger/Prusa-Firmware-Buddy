#include "menu_items_aux_chamber_light.hpp"

#include <common/marlin_vars.hpp>
#include <config_store/store_instance.hpp>
#include <gcode/inject_queue_actions.hpp>
#include <gui/menu_item/menu_item_utils.hpp>
#include <hwio_pindef.h>
#include <marlin_client.hpp>
#include <option/has_i2c_expander.h>
#include <timing.h>

static_assert(HAS_I2C_EXPANDER(), "The aux chamber light is driven by the IO expander");

namespace {

constexpr uint8_t pin_mask = 1 << 0;

/// How long the printer gets to follow a change of the switch before the switch goes back to what
/// the printer has
constexpr int32_t change_timeout_ms = 3000;

bool stored_state() {
    const bool is_output = !(config_store().io_expander_config_register.get() & pin_mask);
    return is_output && (config_store().io_expander_output_register.get() & pin_mask);
}

} // namespace

MI_AUX_CHAMBER_LIGHT::MI_AUX_CHAMBER_LIGHT()
    : WI_ICON_SWITCH_OFF_ON_t(stored_state(), _("Aux Chamber Light"), nullptr, is_enabled_t::yes,
        buddy::hw::io_expander2.is_initialized() ? is_hidden_t::no : is_hidden_t::yes) {}

void MI_AUX_CHAMBER_LIGHT::OnChange(size_t) {
    // The expander is polled for input pins from the marlin task, and its register reads are not
    // atomic on the bus, so the pin is driven from that task too.
    const bool sent = marlin_client::inject("M262 P0 B0")
        && (value() ? marlin_client::inject("M264 P0 B1") : marlin_client::inject("M264 P0 B0"));
    if (!sent) {
        set_value(stored_state());
        return;
    }
    change_pending_since_ms_ = ticks_ms();
}

void MI_AUX_CHAMBER_LIGHT::Loop() {
    loop_gcode_inject_menu_item(*this, { .update_enabled = true, .update_icon = true });

    // The commands of a change take a while to get to the queue and from it to the pin. Until the
    // printer has what the switch shows, the empty queue does not say that they have run.
    if (change_pending_since_ms_) {
        if (stored_state() != static_cast<bool>(value()) && ticks_diff(ticks_ms(), *change_pending_since_ms_) < change_timeout_ms) {
            return;
        }
        change_pending_since_ms_.reset();
    }

    // Show what the printer has, which a failed command or G-code may have made different
    if (marlin_vars().inject_queue_empty) {
        set_value(stored_state());
    }
}
