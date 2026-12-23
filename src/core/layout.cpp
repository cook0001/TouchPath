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

#include "core/layout.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace touchpath {

namespace {

constexpr float kEdgeMargin = 8.0f;
constexpr float kButtonWidth = 52.0f;
constexpr float kButtonHeight = 36.0f;
constexpr float kButtonGap = 6.0f;
constexpr float kDockHeaderHeight = 22.0f;
constexpr float kCollapseWidth = 20.0f;
constexpr float kCollapseHeight = 56.0f;

float ComputeButtonHeight(float available_h, size_t count, float& gap) noexcept {
    if (count == 0) return kButtonHeight;
    if (count == 1) return std::clamp(available_h, 20.0f, kButtonHeight);
    float total_gaps = static_cast<float>(count - 1) * gap;
    float ideal = (available_h - total_gaps) / static_cast<float>(count);
    if (ideal < 24.0f) {
        gap = 3.0f;
        total_gaps = static_cast<float>(count - 1) * gap;
        ideal = (available_h - total_gaps) / static_cast<float>(count);
    }
    return std::clamp(ideal, 16.0f, kButtonHeight);
}

void PlaceColumn(std::vector<HudButton>& out, float x, float top_y, float btn_w, float btn_h,
                 float gap, const std::vector<std::tuple<ButtonId, std::string, bool>>& defs) {
    float y = top_y;
    for (const auto& [id, label, accent] : defs) {
        out.push_back(HudButton{
            .id = id,
            .label = label,
            .rect = {x, y, x + btn_w, y + btn_h},
            .accent_when_active = accent,
        });
        y += btn_h + gap;
    }
}

void ComputeDockBounds(float width_dip, float height_dip, const Config& cfg, float& out_min_x,
                       float& out_max_x, float& out_min_y, float& out_max_y, float& out_pad_w,
                       float& out_pad_h) noexcept {
    const float rail_clearance = kEdgeMargin + kButtonWidth + 10.0f;
    const float usable_w = std::max(120.0f, width_dip - rail_clearance * 2.0f);
    const float usable_h = std::max(100.0f, height_dip - cfg.fullscreen_top_inset_dip - kEdgeMargin * 2.0f);

    out_pad_w = std::min(cfg.dock_pad_width_dip, usable_w);
    out_pad_h = std::min(cfg.dock_pad_height_dip, usable_h);

    out_min_x = rail_clearance;
    out_max_x = std::max(out_min_x, width_dip - rail_clearance - out_pad_w);
    out_min_y = cfg.fullscreen_top_inset_dip + kEdgeMargin;
    out_max_y = std::max(out_min_y, height_dip - kEdgeMargin - out_pad_h);
}

}  // namespace

std::optional<ButtonId> HudLayout::HitTestButton(Vec2 dip_pos) const noexcept {
    for (const auto& b : buttons) {
        if (b.rect.Contains(dip_pos)) return b.id;
    }
    return std::nullopt;
}

bool HudLayout::HitTestDockHeader(Vec2 dip_pos) const noexcept {
    return !dock_pad_header_rect.Empty() && dock_pad_header_rect.Contains(dip_pos);
}

bool HudLayout::HitTestDockBody(Vec2 dip_pos) const noexcept {
    if (dock_pad_rect.Empty()) return false;
    return dock_pad_rect.Contains(dip_pos) && !dock_pad_header_rect.Contains(dip_pos);
}

bool HudLayout::IsInteractiveAt(Vec2 dip_pos) const noexcept {
    return HitTestButton(dip_pos).has_value() || (!dock_pad_rect.Empty() && dock_pad_rect.Contains(dip_pos));
}

HudLayout ComputeHudLayout(float width_dip, float height_dip, const Config& cfg, PadMode pad_mode,
                           bool collapsed, bool dialogue_open) {
    HudLayout layout;
    layout.width_dip = width_dip;
    layout.height_dip = height_dip;

    if (width_dip < 120.0f || height_dip < 120.0f) return layout;

    const float right_edge_x = width_dip - kEdgeMargin;
    const float top_safe = cfg.fullscreen_top_inset_dip + kEdgeMargin;
    const float available_h = std::max(80.0f, height_dip - top_safe - kEdgeMargin);

    if (collapsed) {
        const float tab_x = cfg.left_handed ? kEdgeMargin : (right_edge_x - kCollapseWidth);
        const float tab_y = top_safe + (available_h - kCollapseHeight) * 0.5f;
        layout.buttons.push_back(HudButton{
            .id = ButtonId::Collapse,
            .label = cfg.left_handed ? ">" : "<",
            .rect = {tab_x, tab_y, tab_x + kCollapseWidth, tab_y + kCollapseHeight},
            .accent_when_active = false,
        });
        return layout;
    }

    // Modifier & keyboard-replacement rail
    std::vector<std::tuple<ButtonId, std::string, bool>> mod_rail = {
        {ButtonId::Shift, "SHFT", true},
        {ButtonId::Ctrl, "CTRL", true},
        {ButtonId::Rmb, "RMB", true},
        {ButtonId::Mmb, "CAM", true},
        {ButtonId::LmbDrag, "DRAG", true},
        {ButtonId::Esc, "ESC", false},
        {ButtonId::Space, "SPC", false},
        {ButtonId::DialogueToggle, "1-5", true},
        {ButtonId::TouchKeyboard, "KB", false},
    };

    // Hotkey & mode rail
    std::vector<std::tuple<ButtonId, std::string, bool>> key_rail;
    key_rail.emplace_back(ButtonId::PadMode, PadModeLabel(pad_mode), pad_mode == PadMode::Fullscreen);
    const size_t custom_count = std::min<size_t>(cfg.custom_keys.size(), 8);
    for (size_t i = 0; i < custom_count; ++i) {
        const auto id = static_cast<ButtonId>(static_cast<uint8_t>(ButtonId::Custom0) + i);
        key_rail.emplace_back(id, cfg.custom_keys[i].label, false);
    }
    key_rail.emplace_back(ButtonId::Collapse, cfg.left_handed ? "<" : ">", false);

    float mod_gap = kButtonGap;
    float key_gap = kButtonGap;
    const float mod_btn_h = ComputeButtonHeight(available_h, mod_rail.size(), mod_gap);
    const float key_btn_h = ComputeButtonHeight(available_h, key_rail.size(), key_gap);

    const float mod_total_h =
        static_cast<float>(mod_rail.size()) * mod_btn_h +
        static_cast<float>(mod_rail.size() - 1) * mod_gap;
    const float key_total_h =
        static_cast<float>(key_rail.size()) * key_btn_h +
        static_cast<float>(key_rail.size() - 1) * key_gap;

    const float mod_x = cfg.left_handed ? (right_edge_x - kButtonWidth) : kEdgeMargin;
    const float key_x = cfg.left_handed ? kEdgeMargin : (right_edge_x - kButtonWidth);

    const float mod_top = top_safe + std::max(0.0f, (available_h - mod_total_h) * 0.5f);
    const float key_top = top_safe + std::max(0.0f, (available_h - key_total_h) * 0.5f);

    PlaceColumn(layout.buttons, mod_x, mod_top, kButtonWidth, mod_btn_h, mod_gap, mod_rail);
    PlaceColumn(layout.buttons, key_x, key_top, kButtonWidth, key_btn_h, key_gap, key_rail);

    if (dialogue_open) {
        std::vector<std::tuple<ButtonId, std::string, bool>> dlg_rail = {
            {ButtonId::Dialogue1, "1", false},
            {ButtonId::Dialogue2, "2", false},
            {ButtonId::Dialogue3, "3", false},
            {ButtonId::Dialogue4, "4", false},
            {ButtonId::Dialogue5, "5", false},
        };
        const float dlg_w = 40.0f;
        const float dlg_x = cfg.left_handed ? (mod_x - kButtonGap - dlg_w) : (mod_x + kButtonWidth + kButtonGap);
        float dlg_gap = kButtonGap;
        const float dlg_btn_h = ComputeButtonHeight(available_h, dlg_rail.size(), dlg_gap);
        const float dlg_total_h =
            static_cast<float>(dlg_rail.size()) * dlg_btn_h +
            static_cast<float>(dlg_rail.size() - 1) * dlg_gap;
        const float dlg_top = top_safe + std::max(0.0f, (available_h - dlg_total_h) * 0.5f);
        PlaceColumn(layout.buttons, dlg_x, dlg_top, dlg_w, dlg_btn_h, dlg_gap, dlg_rail);
    }

    if (pad_mode == PadMode::Docked) {
        float min_x = 0.0f, max_x = 0.0f, min_y = 0.0f, max_y = 0.0f, pad_w = 0.0f, pad_h = 0.0f;
        ComputeDockBounds(width_dip, height_dip, cfg, min_x, max_x, min_y, max_y, pad_w, pad_h);

        float pad_x = cfg.left_handed ? min_x : max_x;
        float pad_y = max_y;

        if (cfg.dock_pad_x_norm >= 0.0f && cfg.dock_pad_y_norm >= 0.0f) {
            pad_x = min_x + std::clamp(cfg.dock_pad_x_norm, 0.0f, 1.0f) * (max_x - min_x);
            pad_y = min_y + std::clamp(cfg.dock_pad_y_norm, 0.0f, 1.0f) * (max_y - min_y);
        }

        layout.dock_pad_rect = {pad_x, pad_y, pad_x + pad_w, pad_y + pad_h};
        layout.dock_pad_header_rect = {pad_x, pad_y, pad_x + pad_w, pad_y + kDockHeaderHeight};
    }

    return layout;
}

Vec2 NormalizeDockPosition(Vec2 top_left_dip, float width_dip, float height_dip, const Config& cfg) {
    float min_x = 0.0f, max_x = 0.0f, min_y = 0.0f, max_y = 0.0f, pad_w = 0.0f, pad_h = 0.0f;
    ComputeDockBounds(width_dip, height_dip, cfg, min_x, max_x, min_y, max_y, pad_w, pad_h);

    const float span_x = max_x - min_x;
    const float span_y = max_y - min_y;
    const float nx = (span_x > 1.0f) ? std::clamp((top_left_dip.x - min_x) / span_x, 0.0f, 1.0f) : 0.0f;
    const float ny = (span_y > 1.0f) ? std::clamp((top_left_dip.y - min_y) / span_y, 0.0f, 1.0f) : 0.0f;
    return {nx, ny};
}

}  // namespace touchpath
