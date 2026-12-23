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
#include "win32/com_ptr.hpp"

#include <functional>
#include <vector>

namespace touchpath::win32 {

struct TrackpadCallbacks {
    std::function<void(const std::vector<Action>&)> on_actions;
    std::function<void()> on_non_touch_detected;
};

// Invisible full-viewport WM_POINTER capture surface for Fullscreen Trackpad mode.
// Uses LWA_ALPHA (alpha = 1) + a 5x5 pixel cursor cutout region so SendInput mouse
// hover, clicks, drags, and scroll wheels pass straight through to RuneLite.
class TrackpadWindow {
public:
    TrackpadWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine);
    ~TrackpadWindow();

    TrackpadWindow(const TrackpadWindow&) = delete;
    TrackpadWindow& operator=(const TrackpadWindow&) = delete;

    bool Create(HINSTANCE instance, TrackpadCallbacks callbacks);
    void Destroy();

    void SetBounds(const RECT& target_bounds, float top_inset_dip, HWND insert_after_hwnd);
    void Show(HWND insert_after_hwnd);
    void Hide();
    bool IsVisible() const noexcept { return visible_; }

    // Moves the 5x5 pixel cutout to the current hardware cursor hotspot.
    void SyncCursorCutout();

    HWND Handle() const noexcept { return hwnd_; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);
    Vec2 ScreenPixelToLocalDip(POINT pt) const noexcept;

    ButtonStateManager& buttons_;
    GestureEngine& gesture_engine_;
    TrackpadCallbacks callbacks_;

    HWND hwnd_ = nullptr;
    RECT bounds_{};
    float dpi_ = 96.0f;
    bool visible_ = false;

    int last_cutout_x_ = -99999;
    int last_cutout_y_ = -99999;
    std::vector<Action> action_scratch_;
};

}  // namespace touchpath::win32
