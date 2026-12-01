/// @file
#pragma once

#include <array>

#include <feature/firmware_install/firmware_install.hpp>
#include <MItem_menus.hpp>
#include <screen_menu.hpp>
#include <window_menu_virtual.hpp>
#include <WindowMenuItems.hpp>

namespace screen_firmware_install {

/// A firmware file on the USB drive. Clicking it installs the firmware, after a confirmation.
class MI_FIRMWARE_FILE final : public IWindowMenuItem {

public:
    MI_FIRMWARE_FILE(const firmware_install::ShortFilename &file);

protected:
    void click(IWindowMenu &) final;

private:
    const firmware_install::ShortFilename file_;

    /// Version of the firmware and the long name of the file
    std::array<char, 96> label_;
};

/// Shown when there is no firmware file on the USB drive
class MI_NO_FIRMWARE_FILE final : public IWindowMenuItem {
public:
    MI_NO_FIRMWARE_FILE();
};

class WindowMenuFirmwareInstall final : public WindowMenuVirtual {

public:
    WindowMenuFirmwareInstall(window_t *parent, Rect16 rect);

public:
    int item_count() const final;

protected:
    void setup_item(ItemVariant &variant, int index) final;

private:
    std::array<firmware_install::ShortFilename, 8> files_;
    size_t file_count_ = 0;
};

class ScreenFirmwareInstall final : public ScreenMenuBase<WindowMenuFirmwareInstall> {
public:
    ScreenFirmwareInstall();
};

} // namespace screen_firmware_install

using ScreenFirmwareInstall = screen_firmware_install::ScreenFirmwareInstall;

class MI_FIRMWARE_INSTALL final : public MI_SCREEN_BASE {
public:
    MI_FIRMWARE_INSTALL();
};
