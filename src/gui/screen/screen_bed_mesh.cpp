#include "screen_bed_mesh.hpp"

#include <algorithm>
#include <cstdlib>

#include <display.hpp>
#include <ScreenFactory.hpp>
#include <sound.hpp>
#include <utils/string_builder.hpp>

namespace {

inline constexpr PhaseResponses responses_back = { Response::Back, Response::_none, Response::_none, Response::_none };

constexpr int16_t margin = 16;
constexpr int16_t map_top = GuiDefaults::HeaderHeight + 8;

/// The map is a square as high as what is left between the header and the button
constexpr int16_t map_size = GuiDefaults::ScreenHeight - map_top - GuiDefaults::ButtonHeight - 2 * GuiDefaults::FramePadding;
constexpr Rect16 map_rect { margin, map_top, map_size, map_size };
constexpr Rect16 info_rect { 2 * margin + map_size, map_top, GuiDefaults::ScreenWidth - 3 * margin - map_size, map_size };

/// A point this far from the average gets the full color [um].
/// A flatter bed does not use the whole scale, for its map not to look as bad as the one of a bent bed.
constexpr int32_t min_color_range = 100;

constexpr Color color_not_measured = Color::from_rgb(64, 64, 64);

/// \param position -255 for the lowest points (blue), 0 for the average (green), 255 for the highest points (red)
constexpr Color height_color(int32_t position) {
    position = std::clamp<int32_t>(position, -255, 255);
    if (position < 0) {
        return Color::from_rgb(0, 200 + position * 200 / 255, -position);
    } else if (position < 128) {
        // Green to yellow
        return Color::from_rgb(position * 2, 200 + position * 55 / 128, 0);
    } else {
        // Yellow to red
        return Color::from_rgb(255, (255 - position) * 2, 0);
    }
}

} // namespace

WindowBedMeshMap::WindowBedMeshMap(window_t *parent, Rect16 rect)
    : window_t(parent, rect) {
    marlin_client::read_bed_mesh(mesh_);

    int32_t sum = 0;
    for (const int16_t point : mesh_) {
        if (point == marlin_client::bed_mesh_point_unknown) {
            continue;
        }

        highest_ = (measured_count_ == 0) ? point : std::max(highest_, point);
        lowest_ = (measured_count_ == 0) ? point : std::min(lowest_, point);
        sum += point;
        measured_count_++;
    }
    if (measured_count_ > 0) {
        average_ = sum / measured_count_;
    }
}

void WindowBedMeshMap::unconditionalDraw() {
    window_t::unconditionalDraw();

    const int16_t cell_width = Width() / marlin_client::bed_mesh_columns;
    const int16_t cell_height = Height() / marlin_client::bed_mesh_rows;
    const int32_t color_range = std::max({ highest_ - average_, average_ - lowest_, min_color_range });

    for (size_t row = 0; row < marlin_client::bed_mesh_rows; row++) {
        for (size_t column = 0; column < marlin_client::bed_mesh_columns; column++) {
            const int16_t point = mesh_[row * marlin_client::bed_mesh_columns + column];
            const Color color = (point == marlin_client::bed_mesh_point_unknown)
                ? color_not_measured
                : height_color((point - average_) * 255 / color_range);

            // The first row of the mesh is the front of the bed, which goes to the bottom
            const int16_t left = Left() + column * cell_width;
            const int16_t top = Top() + (marlin_client::bed_mesh_rows - 1 - row) * cell_height;
            display::fill_rect(Rect16(left, top, cell_width - 1, cell_height - 1), color);
        }
    }
}

ScreenBedMesh::ScreenBedMesh()
    : screen_t()
    , header(this)
    , map(this, map_rect)
    , info(this, info_rect, is_multiline::yes)
    , radio(this, GuiDefaults::GetButtonRect(GetRect()), responses_back) {
    CaptureNormalWindow(radio);

    header.SetText(_("BED MESH"));

    StringBuilder info_builder(info_text);
    if (map.is_measured()) {
        info_builder.append_string_view(_("Highest"));
        info_builder.append_printf(": %+.2f mm\n", static_cast<double>(map.highest()) / 1000);
        info_builder.append_string_view(_("Lowest"));
        info_builder.append_printf(": %+.2f mm\n", static_cast<double>(map.lowest()) / 1000);
        info_builder.append_string_view(_("Difference"));
        info_builder.append_printf(": %.2f mm\n\n", static_cast<double>(map.highest() - map.lowest()) / 1000);
        info_builder.append_string_view(_("High spots are red, low spots are blue. The front of the bed is at the bottom."));
    } else {
        info_builder.append_string_view(_("The bed has not been measured yet. It is measured at the start of a print."));
    }
    info.SetAlignment(Align_t::LeftTop());
    info.SetText(string_view_utf8::MakeRAM(info_text.data()));
}

void ScreenBedMesh::windowEvent(window_t *, GUI_event_t event, void *) {
    switch (event) {

    case GUI_event_t::CHILD_CLICK:
        close_screen();
        break;

    // Touch swipe left/right = selecting the "back" response
    case GUI_event_t::TOUCH_SWIPE_LEFT:
    case GUI_event_t::TOUCH_SWIPE_RIGHT:
        sound::play(SoundType::button_echo);
        close_screen();
        break;

    default:
        break;
    }
}

MI_BED_MESH::MI_BED_MESH()
    : MI_SCREEN_BASE(ScreenFactory::Screen<ScreenBedMesh>, N_("Bed Mesh Map")) {
}
