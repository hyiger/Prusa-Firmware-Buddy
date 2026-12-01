/// @file
#include "screen_tool_nozzle_clean.hpp"

#include <screen_menu.hpp>
#include <window_menu_virtual.hpp>
#include <window_msgbox.hpp>
#include <window_dlg_wait.hpp>
#include <WindowMenuItems.hpp>
#include <dynamic_index_mapping.hpp>
#include <common/marlin_client.hpp>
#include <common/marlin_vars.hpp>
#include <utils/string_builder.hpp>
#include <tool_nozzle_cleaning.hpp>

using nozzle_cleaner::ToolSet;

namespace {

ToolSet enabled_tools() {
    ToolSet result;
    for (const auto tool : PhysicalToolIndex::all().skip_all_disabled()) {
        result.set(tool.to_raw());
    }
    return result;
}

/// Selects one tool, and shows what its nozzle will be heated to.
/// The selection outlives the items, which come and go as the menu scrolls.
class MenuItemTool final : public WI_ICON_SWITCH_OFF_ON_t {

public:
    MenuItemTool(ToolSet &selection, PhysicalToolIndex tool)
        : WI_ICON_SWITCH_OFF_ON_t(selection.test(tool.to_raw()), {})
        , selection_(selection)
        , tool_(tool) {

        StringBuilder sb(label_buffer_);
        StringViewUtf8Parameters<4> name_params;
        sb.append_string_view(tool.display_name(name_params));
        sb.append_string(": ");

        const auto cleaning = nozzle_cleaner::tool_cleaning_temperature(tool);
        if (cleaning.filament) {
            cleaning.filament.build_name_with_info(sb);
            sb.append_printf(" %i\xC2\xB0\x43", cleaning.temperature);
        } else {
            sb.append_string_view(_("Unknown"));
        }
        SetLabel(string_view_utf8::MakeRAM(label_buffer_.data()));

        set_enabled(tool.is_enabled());
    }

protected:
    void Loop() override {
        set_value(selection_.test(tool_.to_raw()));
    }

    void OnChange(size_t) override {
        selection_.set(tool_.to_raw(), value());
    }

private:
    ToolSet &selection_;
    const PhysicalToolIndex tool_;
    std::array<char, 48> label_buffer_;
};

class MenuItemAllTools final : public WI_ICON_SWITCH_OFF_ON_t {

public:
    MenuItemAllTools(ToolSet &selection)
        : WI_ICON_SWITCH_OFF_ON_t(selection == enabled_tools(), _("All Tools"))
        , selection_(selection) {}

protected:
    void Loop() override {
        set_value(selection_ == enabled_tools());
    }

    void OnChange(size_t) override {
        selection_ = value() ? enabled_tools() : ToolSet {};
    }

private:
    ToolSet &selection_;
};

class MenuItemCleanSelected final : public IWindowMenuItem {

public:
    MenuItemCleanSelected(ToolSet &selection)
        : IWindowMenuItem(_("Clean Selected Nozzles"))
        , selection_(selection) {}

protected:
    void Loop() override {
        set_enabled(selection_.any() && !marlin_vars().is_processing);
    }

    void click(IWindowMenu &) override {
        bool any_filament_unknown = false;
        for (const auto tool : PhysicalToolIndex::all()) {
            any_filament_unknown |= selection_.test(tool.to_raw()) && !nozzle_cleaner::tool_cleaning_temperature(tool).filament;
        }
        if (any_filament_unknown) {
            StringViewUtf8Parameters<8> params;
            const auto question = _("The printer does not remember what filament some of the selected tools had loaded.\n\nClean their nozzles at %i\xC2\xB0\x43?")
                                      .formatted(params, nozzle_cleaner::unknown_filament_cleaning_temperature);
            if (MsgBoxQuestion(question, Responses_YesNo) != Response::Yes) {
                return;
            }
        }

        marlin_client::gcode_printf("M1970 F%lu", selection_.to_ulong());

        // A second click then does not clean the same nozzles again
        selection_.reset();

        window_dlg_wait_t::wait_for_gcodes_to_finish();

        // The cleaning ends with the last tool in its dock. It says nothing when it stops short of
        // that, unless a tool could not be picked up, which leaves the head empty.
        if (const auto tool = PhysicalToolIndex::currently_selected_opt()) {
            StringViewUtf8Parameters<4> params;
            MsgBoxWarning(_("The nozzle cleaning did not finish.\n\nTool %i is still on the head, and its nozzle may be hot.").formatted(params, tool->display_index()), Responses_Ok);
        }
    }

private:
    ToolSet &selection_;
};

enum class Item {
    return_,
    all_tools,
    tool,
    clean_selected,
};

constexpr auto index_mapping_items = std::to_array<DynamicIndexMappingRecord<Item>>({
    Item::return_,
    Item::all_tools,
    { Item::tool, DynamicIndexMappingType::dynamic_section },
    Item::clean_selected,
});

class MenuToolNozzleClean : public WindowMenuVirtual {

public:
    MenuToolNozzleClean(window_frame_t *parent, Rect16 rect)
        : WindowMenuVirtual(parent, rect, CloseScreenReturnBehavior::yes) {

        index_mapping_.set_section_size<Item::tool>(PhysicalToolIndex::enabled_range_size());
        setup_items();
    }

    int item_count() const final {
        return index_mapping_.total_item_count();
    }

    void setup_item(ItemVariant &variant, int index) final {
        const auto m = index_mapping_.from_index(index);

        switch (m.item) {

        case Item::return_:
            variant.emplace<MI_RETURN>();
            break;

        case Item::all_tools:
            variant.emplace<MenuItemAllTools>(selection_);
            break;

        case Item::tool:
            variant.emplace<MenuItemTool>(selection_, PhysicalToolIndex::from_raw(m.pos_in_section));
            break;

        case Item::clean_selected:
            variant.emplace<MenuItemCleanSelected>(selection_);
            break;
        }
    }

private:
    ToolSet selection_;
    DynamicIndexMapping<index_mapping_items> index_mapping_;
};

class ScreenToolNozzleClean : public ScreenMenuBase<MenuToolNozzleClean> {

public:
    ScreenToolNozzleClean()
        : ScreenMenuBase(nullptr, _("CLEAN NOZZLES"), EFooter::Off) {}
};

} // namespace

ScreenFactory::Creator screen_tool_nozzle_clean_creator() {
    return ScreenFactory::Screen<ScreenToolNozzleClean>;
}
