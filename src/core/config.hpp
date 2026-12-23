// SPDX-License-Identifier: CPAL-1.0
// Copyright (c) 2026 Daniel Cook (cook0001), d/b/a PatchCraft. All Rights Reserved.
//
// The contents of this file are subject to the Common Public Attribution License
// Version 1.0 (the "License"); you may not use this file except in compliance
// with the License. You may obtain a copy of the License at
// https://opensource.org/license/CPAL-1.0. The License is based on the Mozilla
// Public License Version 1.1 but Sections 14 and 15 have been added to cover use
// of software over a computer network and provide for limited attribution for
// the Original Developer. In addition, Exhibit A has been modified to be
// consistent with Exhibit B.
//
// Software distributed under the License is distributed on an "AS IS" basis,
// WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License for
// the specific language governing rights and limitations under the License.
//
// The Original Code is TouchPath.
// The Initial Developer of the Original Code is Daniel Cook (cook0001).
// Commercial dual-licensing is available at https://patchcraft.dev/licensing/.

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
