#include "menu_items_settings_backup.hpp"

#include <common/sys.hpp>
#include <feature/settings_backup/settings_backup.hpp>
#include <marlin_client.hpp>
#include <utils/string_builder.hpp>
#include <window_msgbox.hpp>

#include <unistd.h>

MI_SETTINGS_BACKUP::MI_SETTINGS_BACKUP()
    : IWindowMenuItem(_("Back Up Settings")) {
}

void MI_SETTINGS_BACKUP::click(IWindowMenu &) {
    if (access(settings_backup::file_path, F_OK) == 0
        && MsgBoxQuestion(_("There is a backup of the settings on the USB drive already. Replace it?"), Responses_YesNo, 1) != Response::Yes) {
        return;
    }

    if (settings_backup::backup()) {
        MsgBoxInfo(_("The settings were saved to settings_backup.bin on the USB drive. The file holds the network passwords, too."), Responses_Ok);
    } else {
        MsgBoxWarning(_("The settings could not be saved. Check the USB drive."), Responses_Ok);
    }
}

MI_SETTINGS_RESTORE::MI_SETTINGS_RESTORE()
    : IWindowMenuItem(_("Restore Settings")) {
}

namespace {

/// \returns whether the printer is idle, and tells the user why not otherwise
bool check_idle_for_restore() {
    if (marlin_client::is_idle()) {
        return true;
    }
    MsgBoxWarning(_("The settings cannot be restored while the printer is printing."), Responses_Ok);
    return false;
}

} // namespace

void MI_SETTINGS_RESTORE::click(IWindowMenu &) {
    if (!check_idle_for_restore()) {
        return;
    }

    settings_backup::Info info;
    switch (settings_backup::check(info)) {

    case settings_backup::CheckResult::ok:
        break;

    case settings_backup::CheckResult::missing:
        MsgBoxWarning(_("There is no backup of the settings (settings_backup.bin) on the USB drive."), Responses_Ok);
        return;

    case settings_backup::CheckResult::invalid:
        MsgBoxWarning(_("The backup of the settings on the USB drive is damaged."), Responses_Ok);
        return;

    case settings_backup::CheckResult::other_printer:
        MsgBoxWarning(_("The backup on the USB drive is of the settings of another printer model."), Responses_Ok);
        return;

    case settings_backup::CheckResult::other_firmware: {
        std::array<char, 200> message;
        StringBuilder message_builder(message);
        message_builder.append_string_view(_("The backup on the USB drive was made by a firmware whose settings differ too much to restore them"));
        message_builder.append_printf(": %s", info.firmware_version.data());
        MsgBoxWarning(string_view_utf8::MakeRAM(message.data()), Responses_Ok);
        return;
    }

    case settings_backup::CheckResult::other_unit:
        if (MsgBoxWarning(_("The backup on the USB drive was not made on this printer. It would bring the calibrations and the network settings of the other printer, its Connect registration included. Restore it anyway?"), Responses_YesNo, 1) != Response::Yes) {
            return;
        }
        break;
    }

    {
        std::array<char, 240> question;
        StringBuilder question_builder(question);
        question_builder.append_string_view(_("Replace all settings of the printer with the backup? The printer will restart."));
        question_builder.append_string("\n\n");
        question_builder.append_string_view(_("Backup made by firmware"));
        question_builder.append_printf(": %s", info.firmware_version.data());
        if (MsgBoxQuestion(string_view_utf8::MakeRAM(question.data()), Responses_YesNo, 1) != Response::Yes) {
            return;
        }
    }

    // PrusaLink or Connect may have started a print while the question was open
    if (!check_idle_for_restore()) {
        return;
    }

    const auto skipped = settings_backup::restore();
    if (!skipped.has_value()) {
        MsgBoxWarning(_("The backup could not be read to its end. The settings read from it were restored, and no other setting was changed. Check the USB drive and restore the settings again after the restart."), Responses_Ok);

    } else if (*skipped > 0) {
        std::array<char, 160> message;
        StringBuilder message_builder(message);
        message_builder.append_string_view(_("Settings in the backup that this firmware does not have were skipped"));
        message_builder.append_printf(": %u", *skipped);
        MsgBoxInfo(string_view_utf8::MakeRAM(message.data()), Responses_Ok);
    }

    sys_reset();
}
