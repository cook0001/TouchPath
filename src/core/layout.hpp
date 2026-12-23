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
