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
#include "core/gesture_engine.hpp"
#include "core/layout.hpp"
#include "win32/com_ptr.hpp"
#include "win32/hud_renderer.hpp"

#include <functional>
#include <unordered_set>
#include <vector>

namespace touchpath::win32 {

struct HudCallbacks {
    std::function<void(const std::vector<Action>&)> on_actions;
    std::function<void(Vec2 norm_pos, bool finished)> on_dock_moved;
};

class HudWindow {
public:
    HudWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine);
    ~HudWindow();

    HudWindow(const HudWindow&) = delete;
    HudWindow& operator=(const HudWindow&) = delete;

    bool Create(HINSTANCE instance, HudCallbacks callbacks);
    void Destroy();

    void SetBoundsAndRedraw(const RECT& bounds, const Config& cfg, PadMode pad_mode, bool collapsed,
                            bool dialogue_open);
    void Redraw(const Config& cfg, PadMode pad_mode, bool collapsed, bool dialogue_open);
    void Show();
    void Hide();
    void ClearActivePointers();

    HWND Handle() const noexcept { return hwnd_; }
    float Dpi() const noexcept { return dpi_; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);

    void HandlePointerDown(UINT32 pointer_id, const POINTER_INFO& pi);
    void HandlePointerUpdate(UINT32 pointer_id, const POINTER_INFO& pi);
    void HandlePointerUpOrCancel(UINT32 pointer_id, const POINTER_INFO& pi, bool cancelled);
    Vec2 ScreenPixelToLocalDip(POINT pt) const noexcept;

    ButtonStateManager& buttons_;
    GestureEngine& gesture_engine_;
    HudRenderer renderer_;
    HudCallbacks callbacks_;

    HWND hwnd_ = nullptr;
    RECT bounds_{};
    float dpi_ = 96.0f;

    Config cached_cfg_;
    PadMode cached_pad_mode_ = PadMode::Docked;
    bool cached_collapsed_ = false;
    bool cached_dialogue_open_ = false;
    HudLayout layout_;

    uint32_t dock_drag_pointer_id_ = 0;
    Vec2 dock_drag_offset_{};
    uint64_t redraw_epoch_ = 0;
    std::unordered_set<uint32_t> pad_pointers_;
    std::vector<Action> action_scratch_;
};

}  // namespace touchpath::win32
