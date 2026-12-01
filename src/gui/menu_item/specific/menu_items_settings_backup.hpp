/// @file
#pragma once

#include "WindowMenuItems.hpp"

/// Writes the printer settings to a backup file on the USB drive
class MI_SETTINGS_BACKUP : public IWindowMenuItem {
public:
    MI_SETTINGS_BACKUP();

protected:
    void click(IWindowMenu &) final;
};

/// Replaces the printer settings with the ones from the backup file on the USB drive, and restarts the printer
class MI_SETTINGS_RESTORE : public IWindowMenuItem {
public:
    MI_SETTINGS_RESTORE();

protected:
    void click(IWindowMenu &) final;
};
