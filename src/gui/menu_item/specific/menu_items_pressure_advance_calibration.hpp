/// @file
#pragma once

#include "WindowMenuItems.hpp"

#include <WindowMenuInfo.hpp>
#include <tool_index.hpp>

/// Turns the calibration of the pressure advance before a print on and off
class MI_PRESSURE_ADVANCE_CALIBRATION : public WI_ICON_SWITCH_OFF_ON_t {
public:
    MI_PRESSURE_ADVANCE_CALIBRATION();
    void OnChange(size_t) final;
};

/// Shows the pressure advance the calibration has come up with for a tool, if it has
class MI_CALIBRATED_PRESSURE_ADVANCE : public WiInfo<8> {
public:
    explicit MI_CALIBRATED_PRESSURE_ADVANCE(PhysicalToolIndex tool);

protected:
    void Loop() override;

private:
    void update();

    const PhysicalToolIndex tool_;
    PhysicalToolIndex::DisplayNameParams label_params_;
};

/// Opens the list of the calibrated pressure advance of each tool.
/// Hidden while the calibration is off and has not come up with anything.
class MI_CALIBRATED_PRESSURE_ADVANCES : public IWindowMenuItem {
public:
    MI_CALIBRATED_PRESSURE_ADVANCES();

protected:
    void click(IWindowMenu &window_menu) override;
};
