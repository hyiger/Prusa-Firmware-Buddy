#include "screen_macros.hpp"

#include <common/marlin_vars.hpp>
#include <directory.hpp>
#include <marlin_client.hpp>
#include <ScreenFactory.hpp>
#include <utils/string_builder.hpp>
#include <window_msgbox.hpp>

#include <cstring>

using namespace screen_macros;

namespace {

/// Where the files run through GCodeFile are looked for
constexpr const char *macros_directory = "/usb/macros";

/// The only kind of files GCodeFile runs
constexpr std::string_view macro_extension = ".gcode";

/// The macro that was run last.
/// The Marlin task reads the name when it gets to run the macro, so it has to outlive the menu.
MacroName running_macro;

/// Finds the macros on the USB drive.
/// \returns number of the macros found, at most \p macros.size()
size_t find_macros(std::span<MacroName> macros) {
    size_t count = 0;

    Directory dir(macros_directory);
    if (!dir) {
        return 0;
    }

    while (count < macros.size()) {
        const struct dirent *entry = dir.read();
        if (!entry) {
            break;
        }

        const std::string_view filename = entry->lfn;
        if (entry->d_type != DT_REG || filename.size() <= macro_extension.size()
            || strncasecmp(filename.data() + filename.size() - macro_extension.size(), macro_extension.data(), macro_extension.size()) != 0) {
            continue;
        }

        // A longer name could not be shown whole, and running a file needs its whole name
        const std::string_view name = filename.substr(0, filename.size() - macro_extension.size());
        if (name.size() >= macros[count].size()) {
            continue;
        }

        memcpy(macros[count].data(), name.data(), name.size());
        macros[count][name.size()] = '\0';
        count++;
    }

    return count;
}

} // namespace

MI_MACRO::MI_MACRO(const MacroName &name)
    : IWindowMenuItem(string_view_utf8 {})
    , name_(name) {
    SetLabel(string_view_utf8::MakeRAM(name_.data()));
}

void MI_MACRO::click(IWindowMenu &) {
    if (!marlin_vars().inject_queue_empty) {
        MsgBoxWarning(_("The printer is busy running G-code. Try again in a moment."), Responses_Ok);
        return;
    }

    std::array<char, 120> question;
    StringBuilder question_builder(question);
    question_builder.append_string_view(_("Run this macro?"));
    question_builder.append_printf("\n\n%s", name_.data());
    if (MsgBoxQuestion(string_view_utf8::MakeRAM(question.data()), Responses_YesNo) != Response::Yes) {
        return;
    }

    running_macro = name_;
    if (!marlin_client::inject(GCodeFile { .filename = running_macro.data() })) {
        MsgBoxWarning(_("The printer is busy running G-code. Try again in a moment."), Responses_Ok);
    }
}

MI_NO_MACROS::MI_NO_MACROS()
    : IWindowMenuItem(_("No G-code files in the macros folder of the USB drive"), nullptr, is_enabled_t::no) {
}

WindowMenuMacros::WindowMenuMacros(window_t *parent, Rect16 rect)
    : WindowMenuVirtual(parent, rect, CloseScreenReturnBehavior::yes)
    , macro_count_(find_macros(macros_)) {
    setup_items();
}

int WindowMenuMacros::item_count() const {
    // The MI_RETURN, and the macros or the MI_NO_MACROS
    return 1 + std::max<size_t>(macro_count_, 1);
}

void WindowMenuMacros::setup_item(ItemVariant &variant, int index) {
    if (index == 0) {
        variant.emplace<MI_RETURN>();

    } else if (macro_count_ == 0) {
        variant.emplace<MI_NO_MACROS>();

    } else {
        // -1 because of the MI_RETURN
        variant.emplace<MI_MACRO>(macros_[index - 1]);
    }
}

ScreenMacros::ScreenMacros()
    : ScreenMenuBase(nullptr, _("MACROS"), EFooter::On) {
}

MI_MACROS::MI_MACROS()
    : MI_SCREEN_BASE(ScreenFactory::Screen<ScreenMacros>, N_("Macros")) {
}
