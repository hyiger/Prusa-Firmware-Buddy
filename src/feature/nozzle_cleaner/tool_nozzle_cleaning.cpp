/// @file
#include "tool_nozzle_cleaning.hpp"

#include "nozzle_cleaner.hpp"

#include <Marlin/src/module/planner.h>
#include <Marlin/src/module/temperature.h>
#include <Marlin/src/module/tool_change.h>
#include <config_store/store_instance.hpp>
#include <feature/print_status_message/print_status_message_guard.hpp>
#include <mapi/parking.hpp>
#include <marlin_server.hpp>
#include <raii/scope_guard.hpp>
#include <utils/variant_utils.hpp>

namespace nozzle_cleaner {

ToolCleaningTemperature tool_cleaning_temperature(PhysicalToolIndex tool) {
    FilamentType filament = FilamentType::none;
    if (const auto virtual_tool = stdext::get_optional<VirtualToolIndex>(tool.currently_selected_virtual_tool())) {
        filament = FilamentType::for_tool(*virtual_tool);
        if (!filament) {
            filament = config_store().get_previous_filament_type(*virtual_tool);
        }
    }

    return {
        .filament = filament,
        .temperature = filament ? filament.parameters().nozzle_temperature : unknown_filament_cleaning_temperature,
    };
}

namespace {

    /// Leaves the tool picked, outside of the nozzle cleaner and with its heater off
    bool wipe_tool_nozzle(PhysicalToolIndex tool, int16_t temperature) {
        // Another tool on the head goes into its dock first
        if (!tool_change(tool, tool_return_t::no_return)) {
            // Outside a print, the toolchanger leaves telling the user to its caller.
            // With a tool on the head, it was the docking of that one that failed.
            if (!PhysicalToolIndex::currently_selected_opt()) {
                marlin_server::set_warning(WarningType::ToolNotPicked);
            }
            return false;
        }

        // A tool that was picked already did not make the toolchanger home, and the cleaner sequences
        // do nothing without a homed X and Y
        mapi::home_if_needed_and_park(mapi::get_parking_position(mapi::ParkPosition::nozzle_cleaner_approach));

        // Heat over the wastebin, which catches what the nozzle drips
        if (planner.draining() || !load_and_execute(Sequence::enter_cleaner)) {
            return false;
        }

        {
            // As at the end of a print, the tool is docked with its heater off
            ScopeGuard heater_off = [tool] {
                thermalManager.setTargetHotend(0, tool);
            };
            thermalManager.setTargetHotend(temperature, tool);

            // Crossing the target is enough to wipe at, and a nozzle that is hotter still wipes well
            const float reached_temperature = thermalManager.degTargetHotend(tool);
            if (!thermalManager.wait_for_hotend(tool, { .early_return_temperature = reached_temperature }) || planner.draining()) {
                return false;
            }

            if (!load_and_execute(Sequence::deep_clean)) {
                return false;
            }
        }

        return mapi::park(mapi::get_parking_position(mapi::ParkPosition::park).without_z_move());
    }

} // namespace

bool clean_tool_nozzles(ToolSet tools, std::optional<int16_t> temperature) {
    // Shown between the steps that have a message of their own
    PrintStatusMessageGuard status_message;
    status_message.update<PrintStatusMessage::nozzle_cleaner>({});

    for (const auto tool : PhysicalToolIndex::all().skip_all_disabled()) {
        if (!tools.test(tool.to_raw())) {
            continue;
        }
        if (!wipe_tool_nozzle(tool, temperature.value_or(tool_cleaning_temperature(tool).temperature))) {
            return false;
        }
    }

    return tool_change(NoTool {}, tool_return_t::no_return);
}

} // namespace nozzle_cleaner
