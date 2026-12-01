/**
 * @file screen_menu_control.hpp
 */
#pragma once

#include "screen_menu.hpp"
#include "MItem_menus.hpp"
#include "MItem_tools.hpp"
#include <option/filament_sensor.h>
#include <option/buddy_enable_connect.h>
#include <option/has_toolchanger.h>
#include <option/has_indx.h>
#include <option/has_selftest.h>
#include <option/has_mmu2.h>
#include <option/has_coldpull.h>
#include <option/has_sheet_profiles.h>
#include <option/has_bed_mesh_map.h>
#include <option/has_delayed_start.h>
#include <option/has_macros_menu.h>
#if HAS_MACROS_MENU()
    #include <screen/screen_macros.hpp>
#endif
#include "MItem_print.hpp"
#if HAS_BED_MESH_MAP()
    #include <screen/screen_bed_mesh.hpp>
#endif
#include <printers.h>
#include "MItem_mmu.hpp"
#include <device/board.h>

#if XL_ENCLOSURE_SUPPORT()
    #include "MItem_enclosure.hpp"
#endif

#if HAS_SHEET_PROFILES()
    #include <MItem_steel_sheets.hpp>
#endif

using ScreenMenuControlSpec = ScreenMenu<EFooter::On,
    MI_RETURN,
#if BUDDY_ENABLE_CONNECT()
    MI_SET_READY,
#endif
#if HAS_DELAYED_START()
    MI_PRINT_START_DELAY,
#endif
    MI_TEMPERATURE_AND_FANS,
    MI_AUTO_HOME,
#if HAS_TOOLCHANGER()
    MI_PICK_PARK_TOOL,
#endif
    MI_MOVE_AXIS,
    MI_DISABLE_MOTORS,
#if HAS_SHEET_PROFILES()
    MI_CURRENT_SHEET_PROFILE,
#endif
#if HAS_INDX()
    MI_FIX_STUCK_NOZZLE,
    MI_CLEAN_NOZZLES,
#endif
    MI_LIVE_ADJUST_Z,
#if HAS_BED_MESH_MAP()
    MI_BED_MESH,
#endif
#if HAS_MACROS_MENU()
    MI_MACROS,
#endif
#if XL_ENCLOSURE_SUPPORT()
    MI_ENCLOSURE_ENABLE,
    MI_ENCLOSURE,
#endif
#if HAS_COLDPULL()
    MI_COLD_PULL,
#endif
#if HAS_MMU2()
    MI_MMU_LOAD_TEST_FILAMENT,
#endif
#if PRINTER_IS_PRUSA_MK3_5() || PRINTER_IS_PRUSA_MINI()
    MI_MESH_BED,
    MI_BED_LEVEL_CORRECTION,
#endif
#if HAS_SELFTEST()
    MI_SELFTEST_SNAKE,
#endif
    MI_ALWAYS_HIDDEN>;

class ScreenMenuControl : public ScreenMenuControlSpec {
public:
    constexpr static const char *label = N_("CONTROL");
    ScreenMenuControl();

protected:
    virtual void windowEvent(window_t *sender, GUI_event_t event, void *param) override;
};
