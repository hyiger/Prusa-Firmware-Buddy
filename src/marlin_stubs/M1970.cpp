#include <option/has_indx.h>

#if HAS_INDX()

    #include "PrusaGcodeSuite.hpp"

    #include <client_response.hpp>
    #include <config_store/store_instance.hpp>
    #include <marlin_server.hpp>
    #include <tool/hotend/hotend.hpp>
    #include <tool_index.hpp>
    #include <tool_nozzle_cleaning.hpp>

/** \addtogroup G-Codes
 * @{
 */

/**
 *### M1970: Clean the nozzles of tools
 *
 * One after another, picks each of the tools, heats its nozzle over the wastebin and wipes it in the
 * nozzle cleaner. The last tool is then put into its dock, with its heater off. No filament is moved.
 * Not available while printing or before the nozzle cleaner is calibrated.
 *
 *#### Usage
 *
 *    M1970 [ T | F | S ]
 *
 *#### Parameters
 *
 * - `T` - Tool to clean (0-based index)
 * - `F` - Bitset of tools to clean, bit 0 for the first tool. Tools without a calibrated dock are
 *   skipped. Without `T` and `F`, the picked tool is cleaned.
 * - `S` - Nozzle temperature to wipe at. For each tool, defaults to the nozzle temperature of the
 *   filament loaded in it or, in an empty tool, of the filament that was unloaded from it. 250 if the
 *   printer remembers neither.
 *
 *#### Examples
 *
 *    M1970 T2      ; Clean the nozzle of the third tool at the temperature of its filament
 *    M1970 F255    ; Clean the nozzles of all eight tools, each at the temperature of its filament
 *    M1970 F5 S230 ; Clean the nozzles of the first and the third tool at 230 C
 */
void PrusaGcodeSuite::M1970() {
    GCodeParser2 p;
    if (!p.parse_marlin_command()) {
        return;
    }

    using OptionError = GCodeParser2::OptionError;
    const auto invalid = [](const auto &result) { return !result && result.error() == OptionError::parse_error; };

    static_assert(PhysicalToolIndex::count <= 16);
    const auto tool_bits = p.option_expected<uint16_t>('F', static_cast<uint16_t>(0), static_cast<uint16_t>((1 << PhysicalToolIndex::count) - 1));
    if (invalid(tool_bits)) {
        return;
    }
    // The index of a dock, as on the display: tool mapping is for prints
    const auto single_tool = p.option_expected<uint8_t>('T', static_cast<uint8_t>(0), static_cast<uint8_t>(PhysicalToolIndex::count - 1));
    if (invalid(single_tool)) {
        return;
    }

    nozzle_cleaner::ToolSet tools { tool_bits.value_or(0) };
    if (single_tool) {
        tools.set(*single_tool);
    } else if (const auto picked_tool = PhysicalToolIndex::currently_selected_opt(); picked_tool && !tool_bits) {
        tools.set(picked_tool->to_raw());
    }

    std::optional<PhysicalToolIndex> first_tool;
    for (const auto tool : PhysicalToolIndex::all()) {
        if (!tool.is_enabled()) {
            tools.reset(tool.to_raw());
        } else if (tools.test(tool.to_raw()) && !first_tool) {
            first_tool = tool;
        }
    }
    if (!first_tool) {
        SERIAL_ERROR_MSG("M1970: no tool to clean");
        return;
    }

    // One head heats all the nozzles
    const auto &hotend_config = Hotend::for_tool(*first_tool).config();
    const auto temperature = p.option_expected<int16_t>('S', static_cast<int16_t>(hotend_config.min_nozzle_temp), static_cast<int16_t>(hotend_config.max_nozzle_temp));
    if (invalid(temperature)) {
        return;
    }

    // The tools end up in their docks and cold, which a print can't recover from
    if (marlin_server::is_printing()) {
        SERIAL_ERROR_MSG("M1970: not available while printing");
        return;
    }

    // The wipe moves the nozzle between the features of the cleaner
    if (config_store().selftest_result_nozzle_cleaner_calibration.get() != TestResult::passed) {
        SERIAL_ERROR_MSG("M1970: nozzle cleaner is not calibrated");
        return;
    }

    marlin_server::FSM_Holder holder { PhaseWait::print_status_message };
    if (!nozzle_cleaner::clean_tool_nozzles(tools, temperature ? std::optional<int16_t>(*temperature) : std::nullopt)) {
        SERIAL_ERROR_MSG("M1970: nozzle cleaning failed");
    }
}

/** @}*/

#endif
