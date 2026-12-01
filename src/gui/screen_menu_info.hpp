/// @file
#pragma once

#include <basic_screen_menu.hpp>
#include "MItem_menus.hpp"
#include <screen_menu_statistics.hpp>

#include <option/has_print_history.h>
#if HAS_PRINT_HISTORY()
    #include <screen/screen_print_history.hpp>
#endif

using ScreenMenuInfo__ = BasicScreenMenu<
    MI_STATISTICS,
#if HAS_PRINT_HISTORY()
    MI_PRINT_HISTORY,
#endif
    MI_NETWORK_STATUS,
    MI_SENSOR_INFO,
    MI_VERSION_INFO,
    MI_HELP_FW_UPDATE>;

class ScreenMenuInfo final : public ScreenMenuInfo__ {
public:
    ScreenMenuInfo();
};
