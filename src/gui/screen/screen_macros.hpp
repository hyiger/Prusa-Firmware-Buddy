/// @file
#pragma once

#include <array>

#include <MItem_menus.hpp>
#include <screen_menu.hpp>
#include <window_menu_virtual.hpp>
#include <WindowMenuItems.hpp>

/// Menu of the G-code files in the macros folder of the USB drive, to run them with a click
namespace screen_macros {

/// Name of a macro: the name of its file without the extension
using MacroName = std::array<char, 32>;

/// A macro. Clicking it runs the G-code of its file, after a confirmation.
class MI_MACRO final : public IWindowMenuItem {

public:
    MI_MACRO(const MacroName &name);

protected:
    void click(IWindowMenu &) final;

private:
    const MacroName name_;
};

/// Shown when there are no macros
class MI_NO_MACROS final : public IWindowMenuItem {
public:
    MI_NO_MACROS();
};

class WindowMenuMacros final : public WindowMenuVirtual {

public:
    WindowMenuMacros(window_t *parent, Rect16 rect);

public:
    int item_count() const final;

protected:
    void setup_item(ItemVariant &variant, int index) final;

private:
    std::array<MacroName, 16> macros_;
    size_t macro_count_ = 0;
};

class ScreenMacros final : public ScreenMenuBase<WindowMenuMacros> {
public:
    ScreenMacros();
};

} // namespace screen_macros

using ScreenMacros = screen_macros::ScreenMacros;

class MI_MACROS final : public MI_SCREEN_BASE {
public:
    MI_MACROS();
};
