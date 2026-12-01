/// @file
#pragma once

#include <array>

#include <gui.hpp>
#include <marlin_client.hpp>
#include <MItem_menus.hpp>
#include <radio_button.hpp>
#include <screen.hpp>
#include <window_header.hpp>
#include <window_text.hpp>

/// Draws the bed leveling mesh as seen from above: a cell per mesh point, colored by how far the
/// point is from the average height of the bed. The front of the bed is at the bottom.
class WindowBedMeshMap : public window_t {

public:
    WindowBedMeshMap(window_t *parent, Rect16 rect);

    /// \returns whether any point of the mesh has been measured
    bool is_measured() const {
        return measured_count_ > 0;
    }

    /// Height of the highest measured point [um]
    int16_t highest() const {
        return highest_;
    }

    /// Height of the lowest measured point [um]
    int16_t lowest() const {
        return lowest_;
    }

protected:
    void unconditionalDraw() override;

private:
    std::array<int16_t, marlin_client::bed_mesh_columns * marlin_client::bed_mesh_rows> mesh_;
    int32_t average_ = 0;
    uint16_t measured_count_ = 0;
    int16_t highest_ = 0;
    int16_t lowest_ = 0;
};

class ScreenBedMesh final : public screen_t {

public:
    ScreenBedMesh();

protected:
    void windowEvent(window_t *sender, GUI_event_t event, void *param) override;

private:
    window_header_t header;
    WindowBedMeshMap map;
    window_text_t info;
    RadioButton radio;

    std::array<char, 200> info_text;
};

class MI_BED_MESH final : public MI_SCREEN_BASE {
public:
    MI_BED_MESH();
};
