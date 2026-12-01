/// @file
#pragma once

#include <window_types.hpp>

/// Turns the backlight of the display off when the user has not touched the printer for a while.
/// To be used from the GUI task only.
namespace display_sleep {

/// To be called when the user turned the knob or touched the screen.
/// \returns whether the input is to be ignored: all it did was to wake the display up
bool on_input();

/// To be called when the state of the knob button changed.
/// \returns whether the state is to be ignored: it belongs to the click that woke the display up
bool on_knob_button(BtnState_t state);

/// Wakes the display up for something on it that the user should see
void wake();

/// Puts the display to sleep when its time has come
void loop();

} // namespace display_sleep
