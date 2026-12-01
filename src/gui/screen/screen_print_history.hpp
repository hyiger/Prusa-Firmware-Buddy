/// @file
#pragma once

#include <array>

#include <MItem_menus.hpp>
#include <screen_menu.hpp>
#include <window_menu_virtual.hpp>
#include <WindowMenuItems.hpp>

namespace screen_print_history {

/// One print of the history. Clicking it shows the details of the print and offers to print the file again.
class MI_PRINT final : public IWindowMenuItem {

public:
    /// \param offset offset of the record of the print in the history file
    MI_PRINT(uint32_t offset);

protected:
    void click(IWindowMenu &) final;

private:
    const uint32_t offset_;
    std::array<char, 96> label_;
};

class WindowMenuPrintHistory final : public WindowMenuVirtual {

public:
    WindowMenuPrintHistory(window_t *parent, Rect16 rect);

public:
    int item_count() const final;

protected:
    void setup_item(ItemVariant &variant, int index) final;

private:
    /// Offsets of the records in the history file, the newest print first
    std::array<uint32_t, 32> offsets_;
    size_t count_ = 0;
};

class ScreenPrintHistory final : public ScreenMenuBase<WindowMenuPrintHistory> {
public:
    ScreenPrintHistory();
};

} // namespace screen_print_history

using ScreenPrintHistory = screen_print_history::ScreenPrintHistory;

class MI_PRINT_HISTORY final : public MI_SCREEN_BASE {
public:
    MI_PRINT_HISTORY();
};
