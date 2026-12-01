#include "screen_print_history.hpp"

#include <feature/print_history/print_history.hpp>
#include <img_resources.hpp>
#include <ScreenFactory.hpp>
#include <marlin_client.hpp>
#include <print_time_module.hpp>
#include <unique_file_ptr.hpp>
#include <utils/string_builder.hpp>
#include <window_msgbox.hpp>

#include <unistd.h>

using namespace screen_print_history;

namespace {

bool read_record(uint32_t offset, print_history::Record &record) {
    unique_file_ptr file(fopen(print_history::file_path, "r"));
    return file && print_history::read_record(file.get(), offset, record);
}

} // namespace

MI_PRINT::MI_PRINT(uint32_t offset)
    : IWindowMenuItem(string_view_utf8 {})
    , offset_(offset) {
    print_history::Record record;
    if (read_record(offset_, record)) {
        strlcpy(label_.data(), record.name.data(), label_.size());
        SetIconId(record.finished ? &img::ok_color_16x16 : &img::nok_color_16x16);
    } else {
        strlcpy(label_.data(), "---", label_.size());
        set_enabled(false);
    }
    SetLabel(string_view_utf8::MakeRAM(label_.data()));
}

void MI_PRINT::click(IWindowMenu &) {
    print_history::Record record;
    if (!read_record(offset_, record)) {
        return;
    }

    std::array<char, sizeof("100d 20h 30m") + 4> duration;
    PrintTime::print_formatted_duration(record.duration_s, duration);

    std::array<char, 160> details;
    StringBuilder details_builder(details);
    details_builder.append_string_view(record.finished ? _("Finished") : _("Stopped"));
    details_builder.append_printf(" %s\n", record.end_time.data());
    details_builder.append_string_view(_("Printing time"));
    details_builder.append_printf(": %s\n", duration.data());
    details_builder.append_string_view(_("Filament used"));
    details_builder.append_printf(": %.2f m", static_cast<double>(record.filament_mm) / 1000);

    // A print cannot be started from the Tune menu of another one
    const bool can_print = marlin_client::is_idle();

    const Response response = MsgBoxBuilder {
        .type = MsgBoxType::titled,
        .text = string_view_utf8::MakeRAM(details.data()),
        .title = string_view_utf8::MakeRAM(record.name.data()),
        .responses = can_print ? PhaseResponses { Response::Print, Response::Back } : PhaseResponses { Response::Back },
        .default_button = can_print ? MsgBoxDefaultButton::b1 : MsgBoxDefaultButton::b0,
    }
                                  .exec();
    if (response != Response::Print) {
        return;
    }

    if (access(record.path.data(), F_OK) != 0) {
        MsgBoxWarning(_("The file is no longer on the USB drive."), Responses_Ok);
        return;
    }

    marlin_client::print_start(record.path.data());
}

WindowMenuPrintHistory::WindowMenuPrintHistory(window_t *parent, Rect16 rect)
    : WindowMenuVirtual(parent, rect, CloseScreenReturnBehavior::yes) {
    if (unique_file_ptr file { fopen(print_history::file_path, "r") }) {
        count_ = print_history::find_last_records(file.get(), offsets_);
    }
    setup_items();
}

int WindowMenuPrintHistory::item_count() const {
    // +1 for the MI_RETURN
    return count_ + 1;
}

void WindowMenuPrintHistory::setup_item(ItemVariant &variant, int index) {
    if (index == 0) {
        variant.emplace<MI_RETURN>();

    } else {
        // -1 because of the MI_RETURN
        variant.emplace<MI_PRINT>(offsets_[index - 1]);
    }
}

ScreenPrintHistory::ScreenPrintHistory()
    : ScreenMenuBase(nullptr, _("PRINT HISTORY"), EFooter::Off) {
}

MI_PRINT_HISTORY::MI_PRINT_HISTORY()
    : MI_SCREEN_BASE(ScreenFactory::Screen<ScreenPrintHistory>, N_("Print History")) {
}
