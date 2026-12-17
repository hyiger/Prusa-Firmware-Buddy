#include "screen_firmware_install.hpp"

#include <lfn.h>
#include <marlin_client.hpp>
#include <ScreenFactory.hpp>
#include <utils/string_builder.hpp>
#include <version/version.hpp>
#include <window_msgbox.hpp>

using namespace screen_firmware_install;

MI_FIRMWARE_FILE::MI_FIRMWARE_FILE(const firmware_install::ShortFilename &file)
    : IWindowMenuItem(string_view_utf8 {})
    , file_(file) {
    StringBuilder label_builder(label_);

    std::array<char, 24> version;
    if (firmware_install::format_version(file_, version)) {
        label_builder.append_printf("%s  ", version.data());
    } else {
        set_enabled(false);
    }

    // The long name of the file is found by its path
    ArrayStringBuilder<sizeof("/usb/") + sizeof(firmware_install::ShortFilename)> path;
    path.append_string(firmware_install::directory);
    path.append_string(file_.data());
    std::array<char, 64> long_name;
    std::array<char, sizeof("/usb/") + sizeof(firmware_install::ShortFilename)> path_buffer;
    strlcpy(path_buffer.data(), path.str(), path_buffer.size());
    get_LFN(long_name.data(), long_name.size(), path_buffer.data());
    label_builder.append_string(long_name.data());

    SetLabel(string_view_utf8::MakeRAM(label_.data()));
}

namespace {

/// \returns whether the printer is idle, and tells the user why not otherwise
bool check_idle() {
    if (marlin_client::is_idle()) {
        return true;
    }
    MsgBoxWarning(_("The firmware cannot be installed while the printer is printing."), Responses_Ok);
    return false;
}

} // namespace

void MI_FIRMWARE_FILE::click(IWindowMenu &) {
    if (!check_idle()) {
        return;
    }

    std::array<char, 280> question;
    StringBuilder question_builder(question);
    question_builder.append_string_view(_("Install the firmware from this file? The printer will restart."));
    question_builder.append_printf("\n\n%s\n\n", label_.data());
    question_builder.append_string_view(_("Running version"));
    question_builder.append_printf(": %s", version::project_version_full);

    if (MsgBoxQuestion(string_view_utf8::MakeRAM(question.data()), Responses_YesNo, 1) != Response::Yes) {
        return;
    }

    // PrusaLink or Connect may have started a print while the question was open
    if (check_idle()) {
        firmware_install::install(file_);
    }
}

MI_NO_FIRMWARE_FILE::MI_NO_FIRMWARE_FILE()
    : IWindowMenuItem(_("No firmware file (.bbf) on the USB drive"), nullptr, is_enabled_t::no) {
}

WindowMenuFirmwareInstall::WindowMenuFirmwareInstall(window_t *parent, Rect16 rect)
    : WindowMenuVirtual(parent, rect, CloseScreenReturnBehavior::yes)
    , file_count_(firmware_install::find_files(files_)) {
    setup_items();
}

int WindowMenuFirmwareInstall::item_count() const {
    // The MI_RETURN, and the files or the MI_NO_FIRMWARE_FILE
    return 1 + std::max<size_t>(file_count_, 1);
}

void WindowMenuFirmwareInstall::setup_item(ItemVariant &variant, int index) {
    if (index == 0) {
        variant.emplace<MI_RETURN>();

    } else if (file_count_ == 0) {
        variant.emplace<MI_NO_FIRMWARE_FILE>();

    } else {
        // -1 because of the MI_RETURN
        variant.emplace<MI_FIRMWARE_FILE>(files_[index - 1]);
    }
}

ScreenFirmwareInstall::ScreenFirmwareInstall()
    : ScreenMenuBase(nullptr, _("INSTALL FIRMWARE"), EFooter::Off) {
}

MI_FIRMWARE_INSTALL::MI_FIRMWARE_INSTALL()
    : MI_SCREEN_BASE(ScreenFactory::Screen<ScreenFirmwareInstall>, N_("Install Firmware")) {
}
