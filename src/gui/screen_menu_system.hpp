/// @file
#pragma once

#include "MItem_menus.hpp"
#include "MItem_tools.hpp"
#include <basic_screen_menu.hpp>
#include <option/has_e2ee_support.h>
#include <option/has_internal_storage_flash.h>
#include <option/has_usb_drive_format.h>
#include <option/has_firmware_install.h>
#if HAS_FIRMWARE_INSTALL()
    #include <screen/screen_firmware_install.hpp>
#endif
#include <option/has_settings_backup.h>
#if HAS_SETTINGS_BACKUP()
    #include <gui/menu_item/specific/menu_items_settings_backup.hpp>
#endif

using ScreenMenuSystemBase = BasicScreenMenu<
    MI_SAVE_DUMP,
    MI_LOG_TO_TXT,
    MI_DEVHASH_IN_QR,
    MI_LOAD_SETTINGS,
#if HAS_SETTINGS_BACKUP()
    MI_SETTINGS_BACKUP,
    MI_SETTINGS_RESTORE,
#endif
#if HAS_FIRMWARE_INSTALL()
    MI_FIRMWARE_INSTALL,
#endif
#if HAS_E2EE_SUPPORT()
    MI_E2EE,
#endif
#if HAS_INTERNAL_STORAGE_FLASH()
    MI_INTERNAL_STORAGE,
#endif
#if HAS_USB_DRIVE_FORMAT()
    MI_FORMAT_USB_DRIVE,
#endif
    MI_OPEN_FACTORY_RESET>;

class ScreenMenuSystem final : public ScreenMenuSystemBase {
public:
    ScreenMenuSystem();
};
