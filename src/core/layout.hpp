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

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/types.hpp"

#include <optional>
#include <string>
#include <vector>

namespace touchpath {

struct HudButton {
    ButtonId id = ButtonId::Shift;
    std::string label;
    Rect rect{};
    bool accent_when_active = false;
};

struct HudLayout {
    float width_dip = 0.0f;
    float height_dip = 0.0f;
    std::vector<HudButton> buttons;

    // Non-empty only when pad_mode == PadMode::Docked && !collapsed
    Rect dock_pad_rect{};
    Rect dock_pad_header_rect{};

    std::optional<ButtonId> HitTestButton(Vec2 dip_pos) const noexcept;
    bool HitTestDockHeader(Vec2 dip_pos) const noexcept;
    bool HitTestDockBody(Vec2 dip_pos) const noexcept;
    bool IsInteractiveAt(Vec2 dip_pos) const noexcept;
};

HudLayout ComputeHudLayout(float width_dip, float height_dip, const Config& cfg, PadMode pad_mode,
                           bool collapsed, bool dialogue_open);

// Clamps a dragged docked trackpad top-left into normalized [0, 1] space
// inside the safe viewport margins.
Vec2 NormalizeDockPosition(Vec2 top_left_dip, float width_dip, float height_dip, const Config& cfg);

}  // namespace touchpath
