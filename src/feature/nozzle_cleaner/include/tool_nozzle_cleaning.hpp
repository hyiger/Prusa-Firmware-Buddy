/// @file
#pragma once

#include <bitset>
#include <cstdint>
#include <optional>

#include <filament.hpp>
#include <tool_index.hpp>

#include <option/has_indx.h>

static_assert(HAS_INDX(), "tool_nozzle_cleaning.hpp included on a build without HAS_INDX()");

namespace nozzle_cleaner {

/// What softens the leftovers on the nozzle of a tool
struct ToolCleaningTemperature {
    /// Filament loaded in the tool or, in an empty tool, the one that was unloaded from it.
    /// FilamentType::none if the printer does not remember any.
    FilamentType filament;

    /// Nozzle temperature of #filament, unknown_filament_cleaning_temperature without one
    int16_t temperature;
};

/// Hot enough for what is commonly printed, as when preheating to load into a nozzle of unknown history
inline constexpr int16_t unknown_filament_cleaning_temperature = 250;

/// Thread-safe
ToolCleaningTemperature tool_cleaning_temperature(PhysicalToolIndex tool);

/// Indexed by PhysicalToolIndex::to_raw()
using ToolSet = std::bitset<PhysicalToolIndex::count>;

/// One after another, picks each of the enabled @p tools, heats its nozzle over the wastebin and wipes it
/// with the heater on. The last tool is then docked, with its heater off. No filament is moved.
/// Stops at the first tool that fails, which then stays on the head unless it was its pick that failed.
/// Only a failed pick is reported to the user.
/// To be called from the marlin thread, outside of a print.
/// @param temperature to wipe all the nozzles at, tool_cleaning_temperature() of each tool by default
/// @return whether all the nozzles were wiped and the last tool docked
bool clean_tool_nozzles(ToolSet tools, std::optional<int16_t> temperature = std::nullopt);

} // namespace nozzle_cleaner
