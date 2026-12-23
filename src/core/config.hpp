#pragma once

#include "core/types.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace touchpath {

struct CustomKeyButton {
    std::string label;
    uint16_t vk = 0;
};

struct Config {
    // Target window matching
    std::vector<std::string> target_processes = {"RuneLite.exe"};
    std::vector<std::string> target_title_prefixes = {"RuneLite"};
    AttachMode attach_mode = AttachMode::AutoTarget;

    // Trackpad & gesture tuning
    PadMode initial_pad_mode = PadMode::Docked;
    float pointer_sensitivity = 1.35f;
    float pointer_acceleration = 0.25f;
    float camera_sensitivity = 1.10f;
    float pinch_pixels_per_notch = 28.0f;
    float scroll_pixels_per_notch = 26.0f;
    bool invert_pinch_zoom = false;
    bool invert_scroll = false;
    uint32_t tap_max_ms = 240;
    float tap_max_move_dip = 12.0f;
    uint32_t modifier_latch_max_ms = 260;

    // HUD layout & appearance
    bool left_handed = false;
    float rail_opacity = 0.84f;
    float dock_pad_width_dip = 230.0f;
    float dock_pad_height_dip = 185.0f;
    float dock_pad_x_norm = -1.0f;  // < 0 uses default corner anchor
    float dock_pad_y_norm = -1.0f;
    float fullscreen_top_inset_dip = 36.0f;

    // Configurable right-rail hotkey buttons (up to 8)
    std::vector<CustomKeyButton> custom_keys = {
        {"INV", vk::kF1},
        {"CMB", vk::kF2},
        {"EQP", vk::kF4},
        {"PRAY", vk::kF5},
        {"MAG", vk::kF6},
    };
};

Config ParseIni(std::string_view ini_text);
std::string SerializeIni(const Config& cfg);

}  // namespace touchpath
