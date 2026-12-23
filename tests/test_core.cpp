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

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/gesture_engine.hpp"
#include "core/layout.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void Expect(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "FAIL [line " << line << "]: " << expr << "\n";
        ++g_failures;
    }
}

#define EXPECT(expr) Expect((expr), #expr, __LINE__)

using namespace touchpath;

template <typename T>
size_t CountActions(const std::vector<Action>& actions) {
    size_t n = 0;
    for (const auto& a : actions) {
        if (std::holds_alternative<T>(a)) ++n;
    }
    return n;
}

void TestConfigRoundTrip() {
    Config orig;
    orig.target_processes = {"RuneLite.exe", "javaw.exe"};
    orig.target_title_prefixes = {"RuneLite", "OSRS"};
    orig.attach_mode = AttachMode::AlwaysVisible;
    orig.initial_pad_mode = PadMode::Fullscreen;
    orig.pointer_sensitivity = 1.75f;
    orig.pointer_acceleration = 0.40f;
    orig.camera_sensitivity = 0.90f;
    orig.pinch_pixels_per_notch = 32.0f;
    orig.scroll_pixels_per_notch = 24.0f;
    orig.invert_pinch_zoom = true;
    orig.invert_scroll = true;
    orig.tap_max_ms = 200;
    orig.tap_max_move_dip = 10.0f;
    orig.modifier_latch_max_ms = 220;
    orig.left_handed = true;
    orig.rail_opacity = 0.72f;
    orig.dock_pad_width_dip = 260.0f;
    orig.dock_pad_height_dip = 200.0f;
    orig.dock_pad_x_norm = 0.25f;
    orig.dock_pad_y_norm = 0.75f;
    orig.fullscreen_top_inset_dip = 40.0f;
    orig.custom_keys = {{"INV", vk::kEscape}, {"PRAY", vk::kF5}, {"MAG", vk::kF6}};

    const std::string ini = SerializeIni(orig);
    const Config parsed = ParseIni(ini);

    EXPECT(parsed.target_processes == orig.target_processes);
    EXPECT(parsed.target_title_prefixes == orig.target_title_prefixes);
    EXPECT(parsed.attach_mode == AttachMode::AlwaysVisible);
    EXPECT(parsed.initial_pad_mode == PadMode::Fullscreen);
    EXPECT(std::abs(parsed.pointer_sensitivity - 1.75f) < 0.01f);
    EXPECT(std::abs(parsed.pointer_acceleration - 0.40f) < 0.01f);
    EXPECT(std::abs(parsed.camera_sensitivity - 0.90f) < 0.01f);
    EXPECT(parsed.invert_pinch_zoom);
    EXPECT(parsed.invert_scroll);
    EXPECT(parsed.tap_max_ms == 200);
    EXPECT(parsed.left_handed);
    EXPECT(std::abs(parsed.dock_pad_x_norm - 0.25f) < 0.01f);
    EXPECT(std::abs(parsed.dock_pad_y_norm - 0.75f) < 0.01f);
    EXPECT(parsed.custom_keys.size() == 3);
    EXPECT(parsed.custom_keys[0].label == "INV" && parsed.custom_keys[0].vk == vk::kEscape);
    EXPECT(parsed.custom_keys[1].label == "PRAY" && parsed.custom_keys[1].vk == vk::kF5);

    // Clamping & key parser checks
    const Config clamped = ParseIni(
        "[trackpad]\npointer_sensitivity = 999.0\ntap_max_ms = 5\n[hud]\nrail_opacity = 0.01\n");
    EXPECT(clamped.pointer_sensitivity <= 5.0f);
    EXPECT(clamped.tap_max_ms >= 80);
    EXPECT(clamped.rail_opacity >= 0.35f);

    EXPECT(ParseKeyName("f1") == vk::kF1);
    EXPECT(ParseKeyName("F12") == vk::kF12);
    EXPECT(ParseKeyName("esc") == vk::kEscape);
    EXPECT(ParseKeyName("space") == vk::kSpace);
    EXPECT(ParseKeyName("0x70") == vk::kF1);
    EXPECT(ParseKeyName("not_a_key") == 0);
}

void TestSingleFingerTapAndRelativeMove() {
    Config cfg;
    cfg.pointer_sensitivity = 1.0f;
    cfg.pointer_acceleration = 0.0f;
    GestureEngine eng(cfg);
    std::vector<Action> out;

    // Quick tap -> left click
    eng.OnPointerDown({1, {100.0f, 100.0f}, 1000}, {}, out);
    eng.OnPointerUp({1, {103.0f, 102.0f}, 1100}, {}, out);
    EXPECT(out.size() == 1);
    EXPECT(std::holds_alternative<MouseClickAction>(out[0]));
    EXPECT(std::get<MouseClickAction>(out[0]).button == MouseButton::Left);
    EXPECT(eng.CurrentState() == GestureEngine::State::Idle);

    // Quick tap with RMB modifier -> right click
    out.clear();
    ActiveModifiers rmb{.rmb_active = true};
    eng.OnPointerDown({2, {100.0f, 100.0f}, 2000}, rmb, out);
    eng.OnPointerUp({2, {101.0f, 101.0f}, 2080}, rmb, out);
    EXPECT(out.size() == 1);
    EXPECT(std::holds_alternative<MouseClickAction>(out[0]));
    EXPECT(std::get<MouseClickAction>(out[0]).button == MouseButton::Right);

    // Long stationary press (> tap_max_ms) -> no click
    out.clear();
    eng.OnPointerDown({3, {50.0f, 50.0f}, 3000}, {}, out);
    eng.OnPointerUp({3, {51.0f, 50.0f}, 3500}, {}, out);
    EXPECT(out.empty());

    // Relative movement accumulates sub-pixel steps and never clicks on release
    out.clear();
    eng.OnPointerDown({4, {100.0f, 100.0f}, 4000}, {}, out);
    eng.OnPointerMove({4, {120.0f, 100.0f}, 4020}, {}, out);  // Crosses tap_max_move_dip (12)
    eng.OnPointerMove({4, {120.4f, 100.0f}, 4030}, {}, out);  // Sub-pixel residual
    eng.OnPointerMove({4, {120.8f, 100.0f}, 4040}, {}, out);
    eng.OnPointerMove({4, {121.3f, 100.0f}, 4050}, {}, out);  // Residual crosses +1
    eng.OnPointerUp({4, {121.3f, 100.0f}, 4060}, {}, out);

    int32_t total_dx = 0;
    for (const auto& a : out) {
        EXPECT(std::holds_alternative<MoveRelativeAction>(a));
        total_dx += std::get<MoveRelativeAction>(a).dx;
    }
    EXPECT(total_dx == 21);
    EXPECT(CountActions<MouseClickAction>(out) == 0);
}

void TestModifierDragModes() {
    Config cfg;
    cfg.pointer_sensitivity = 1.0f;
    cfg.pointer_acceleration = 0.0f;
    cfg.camera_sensitivity = 1.0f;
    GestureEngine eng(cfg);
    std::vector<Action> out;

    // LMB drag modifier: moves with Left held, releases on lift
    ActiveModifiers drag_mod{.lmb_drag_active = true};
    eng.OnPointerDown({1, {10.0f, 10.0f}, 100}, drag_mod, out);
    eng.OnPointerMove({1, {30.0f, 10.0f}, 120}, drag_mod, out);
    EXPECT(eng.HeldButton() == MouseButton::Left);
    eng.OnPointerUp({1, {40.0f, 10.0f}, 140}, drag_mod, out);
    EXPECT(!eng.HeldButton().has_value());
    EXPECT(CountActions<MouseDownAction>(out) == 1);
    EXPECT(CountActions<MouseUpAction>(out) == 1);
    EXPECT(std::get<MouseDownAction>(out.front()).button == MouseButton::Left);
    EXPECT(std::get<MouseUpAction>(out.back()).button == MouseButton::Left);

    // Mid-drag 2nd finger landing must release Left cleanly before switching to TwoFingerPending
    out.clear();
    eng.OnPointerDown({5, {10.0f, 10.0f}, 200}, drag_mod, out);
    eng.OnPointerMove({5, {30.0f, 10.0f}, 220}, drag_mod, out);
    EXPECT(eng.HeldButton() == MouseButton::Left);
    eng.OnPointerDown({6, {80.0f, 10.0f}, 230}, drag_mod, out);
    EXPECT(!eng.HeldButton().has_value());
    EXPECT(CountActions<MouseUpAction>(out) == 1);
    EXPECT(eng.CurrentState() == GestureEngine::State::TwoFingerPending);
    eng.Reset(out);
}

void TestTwoFingerTapCameraAndPinch() {
    Config cfg;
    cfg.camera_sensitivity = 1.0f;
    cfg.pinch_pixels_per_notch = 25.0f;
    GestureEngine eng(cfg);
    std::vector<Action> out;

    // 2-finger tap with staggered lift -> exactly one Right click, no rogue Left click
    eng.OnPointerDown({1, {100.0f, 100.0f}, 1000}, {}, out);
    eng.OnPointerDown({2, {160.0f, 100.0f}, 1015}, {}, out);
    eng.OnPointerUp({1, {101.0f, 101.0f}, 1090}, {}, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::Cooldown);
    eng.OnPointerUp({2, {160.0f, 101.0f}, 1115}, {}, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::Idle);
    EXPECT(out.size() == 1);
    EXPECT(std::holds_alternative<MouseClickAction>(out[0]));
    EXPECT(std::get<MouseClickAction>(out[0]).button == MouseButton::Right);

    // 2-finger parallel drag -> Middle down, relative moves, Middle up + Cooldown
    out.clear();
    eng.OnPointerDown({10, {100.0f, 100.0f}, 2000}, {}, out);
    eng.OnPointerDown({11, {160.0f, 100.0f}, 2010}, {}, out);
    eng.OnPointerMove({10, {120.0f, 100.0f}, 2030}, {}, out);
    eng.OnPointerMove({11, {180.0f, 100.0f}, 2030}, {}, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::TwoFingerCameraDrag);
    EXPECT(eng.HeldButton() == MouseButton::Middle);
    eng.OnPointerUp({10, {120.0f, 100.0f}, 2060}, {}, out);
    EXPECT(!eng.HeldButton().has_value());
    EXPECT(eng.CurrentState() == GestureEngine::State::Cooldown);
    // Remaining finger moving during cooldown emits nothing
    const size_t before_cooldown = out.size();
    eng.OnPointerMove({11, {210.0f, 100.0f}, 2070}, {}, out);
    eng.OnPointerUp({11, {210.0f, 100.0f}, 2080}, {}, out);
    EXPECT(out.size() == before_cooldown);
    EXPECT(CountActions<MouseDownAction>(out) == 1);
    EXPECT(CountActions<MouseUpAction>(out) == 1);

    // 2-finger pinch spread -> positive wheel notches
    out.clear();
    eng.OnPointerDown({20, {100.0f, 100.0f}, 3000}, {}, out);
    eng.OnPointerDown({21, {160.0f, 100.0f}, 3005}, {}, out);
    eng.OnPointerMove({20, {80.0f, 100.0f}, 3025}, {}, out);
    eng.OnPointerMove({21, {195.0f, 100.0f}, 3025}, {}, out);  // Distance 60 -> 115 (+55 = 2 notches)
    EXPECT(eng.CurrentState() == GestureEngine::State::TwoFingerPinch);
    EXPECT(CountActions<MouseWheelAction>(out) == 2);
    for (const auto& a : out) {
        EXPECT(std::get<MouseWheelAction>(a).delta == kWheelDelta);
    }
    eng.Reset(out);

    // 1-finger-anchored pinch (thumb stationary, index spreads after 40ms)
    out.clear();
    eng.OnPointerDown({30, {100.0f, 100.0f}, 4000}, {}, out);
    eng.OnPointerDown({31, {160.0f, 100.0f}, 4005}, {}, out);
    eng.OnPointerMove({31, {195.0f, 100.0f}, 4050}, {}, out);  // +35 DIP spread while finger 30 holds
    EXPECT(eng.CurrentState() == GestureEngine::State::TwoFingerPinch);
    EXPECT(CountActions<MouseWheelAction>(out) == 1);
    EXPECT(std::get<MouseWheelAction>(out[0]).delta == kWheelDelta);
    eng.Reset(out);

    // 2-finger vertical parallel drag -> camera pitch via Middle drag
    out.clear();
    eng.OnPointerDown({40, {100.0f, 100.0f}, 5000}, {}, out);
    eng.OnPointerDown({41, {160.0f, 100.0f}, 5005}, {}, out);
    eng.OnPointerMove({40, {100.0f, 125.0f}, 5025}, {}, out);
    eng.OnPointerMove({41, {160.0f, 125.0f}, 5025}, {}, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::TwoFingerCameraDrag);
    EXPECT(eng.HeldButton() == MouseButton::Middle);
    eng.Reset(out);
}

void TestThreeFingerScrollAndCancel() {
    Config cfg;
    cfg.scroll_pixels_per_notch = 20.0f;
    GestureEngine eng(cfg);
    std::vector<Action> out;

    eng.OnPointerDown({1, {100.0f, 100.0f}, 100}, {}, out);
    eng.OnPointerDown({2, {140.0f, 100.0f}, 105}, {}, out);
    eng.OnPointerDown({3, {180.0f, 100.0f}, 110}, {}, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::ThreeFingerScroll);

    // Move all 3 fingers up by 45 DIPs -> 2 negative wheel notches
    eng.OnPointerMove({1, {100.0f, 55.0f}, 130}, {}, out);
    eng.OnPointerMove({2, {140.0f, 55.0f}, 130}, {}, out);
    eng.OnPointerMove({3, {180.0f, 55.0f}, 130}, {}, out);
    EXPECT(CountActions<MouseWheelAction>(out) == 2);
    EXPECT(std::get<MouseWheelAction>(out[0]).delta == -kWheelDelta);

    // Pointer cancel clears cleanly
    eng.OnPointerCancel(1, out);
    EXPECT(eng.CurrentState() == GestureEngine::State::Cooldown);
    eng.Reset(out);
    EXPECT(eng.CurrentState() == GestureEngine::State::Idle);
}

void TestButtonHoldLatchAndReleaseAll() {
    Config cfg;
    cfg.modifier_latch_max_ms = 250;
    ButtonStateManager mgr(cfg);
    std::vector<Action> out;

    // 1. Standalone quick tap on Shift -> latches ON (KeyDown emitted, no KeyUp yet)
    mgr.OnButtonDown(ButtonId::Shift, 10, 1000, out);
    EXPECT(out.size() == 1 && std::get<KeyDownAction>(out[0]).vk == vk::kLShift);
    out.clear();
    mgr.OnButtonUp(10, 1120, out);
    EXPECT(out.empty());
    EXPECT(mgr.VisualState(ButtonId::Shift).latched);
    EXPECT(mgr.AnyKeyEmittedDown());

    // Second tap unlatches Shift and emits KeyUp
    mgr.OnButtonDown(ButtonId::Shift, 11, 1300, out);
    EXPECT(out.empty());
    mgr.OnButtonUp(11, 1380, out);
    EXPECT(out.size() == 1 && std::get<KeyUpAction>(out[0]).vk == vk::kLShift);
    EXPECT(!mgr.VisualState(ButtonId::Shift).latched);
    EXPECT(!mgr.AnyKeyEmittedDown());

    // 2. Chorded quick press on Shift (used with trackpad) -> does NOT latch
    out.clear();
    mgr.OnButtonDown(ButtonId::Shift, 12, 2000, out);
    mgr.NotifyExternalActivity();
    out.clear();
    mgr.OnButtonUp(12, 2100, out);
    EXPECT(out.size() == 1 && std::get<KeyUpAction>(out[0]).vk == vk::kLShift);
    EXPECT(!mgr.VisualState(ButtonId::Shift).latched);

    // 3. Long hold on Ctrl (> 250ms) -> does NOT latch
    out.clear();
    mgr.OnButtonDown(ButtonId::Ctrl, 13, 3000, out);
    out.clear();
    mgr.OnButtonUp(13, 3400, out);
    EXPECT(out.size() == 1 && std::get<KeyUpAction>(out[0]).vk == vk::kLControl);
    EXPECT(!mgr.VisualState(ButtonId::Ctrl).latched);

    // 4. ReleaseAll clears every latched/held key and pointer modifier
    out.clear();
    mgr.OnButtonDown(ButtonId::Shift, 20, 4000, out);
    mgr.OnButtonUp(20, 4080, out);  // Latched Shift
    mgr.OnButtonDown(ButtonId::Rmb, 21, 4100, out);
    mgr.OnButtonUp(21, 4180, out);  // Latched RMB
    mgr.OnButtonDown(ButtonId::Space, 22, 4200, out);  // Held Space
    EXPECT(mgr.GetActiveModifiers().rmb_active);
    EXPECT(mgr.AnyKeyEmittedDown());

    out.clear();
    mgr.ReleaseAll(out);
    EXPECT(CountActions<KeyUpAction>(out) == 2);  // Shift + Space
    EXPECT(!mgr.AnyKeyEmittedDown());
    EXPECT(!mgr.GetActiveModifiers().rmb_active);
    EXPECT(!mgr.VisualState(ButtonId::Shift).latched);
}

void TestHudLayoutBoundsAndMirroring() {
    Config cfg;
    const auto layout = ComputeHudLayout(1280.0f, 800.0f, cfg, PadMode::Docked, false, true);

    EXPECT(!layout.dock_pad_rect.Empty());
    EXPECT(!layout.dock_pad_header_rect.Empty());
    EXPECT(layout.buttons.size() >= 15);

    for (size_t i = 0; i < layout.buttons.size(); ++i) {
        const Rect& r = layout.buttons[i].rect;
        EXPECT(r.left >= 0.0f && r.top >= 0.0f);
        EXPECT(r.right <= 1280.0f && r.bottom <= 800.0f);
        EXPECT(r.Width() > 0.0f && r.Height() > 0.0f);

        for (size_t j = i + 1; j < layout.buttons.size(); ++j) {
            const Rect& o = layout.buttons[j].rect;
            const bool overlaps =
                (r.left < o.right && r.right > o.left && r.top < o.bottom && r.bottom > o.top);
            EXPECT(!overlaps);
        }
    }

    // Collapsed mode shows only the edge tab and hides dock pad
    const auto collapsed = ComputeHudLayout(1280.0f, 800.0f, cfg, PadMode::Docked, true, true);
    EXPECT(collapsed.buttons.size() == 1);
    EXPECT(collapsed.buttons[0].id == ButtonId::Collapse);
    EXPECT(collapsed.dock_pad_rect.Empty());

    // Tight height stays within window bounds
    const auto compact = ComputeHudLayout(800.0f, 400.0f, cfg, PadMode::Off, false, false);
    EXPECT(compact.dock_pad_rect.Empty());
    for (const auto& b : compact.buttons) {
        EXPECT(b.rect.top >= 0.0f && b.rect.bottom <= 400.0f);
    }

    // Left-handed flips default dock pad to left side
    cfg.left_handed = true;
    const auto lh = ComputeHudLayout(1280.0f, 800.0f, cfg, PadMode::Docked, false, false);
    EXPECT(lh.dock_pad_rect.Center().x < 640.0f);

    // Dock normalization round-trip
    const Vec2 norm = NormalizeDockPosition({400.0f, 300.0f}, 1280.0f, 800.0f, cfg);
    EXPECT(norm.x >= 0.0f && norm.x <= 1.0f);
    EXPECT(norm.y >= 0.0f && norm.y <= 1.0f);
}

}  // namespace

int main() {
    TestConfigRoundTrip();
    TestSingleFingerTapAndRelativeMove();
    TestModifierDragModes();
    TestTwoFingerTapCameraAndPinch();
    TestThreeFingerScrollAndCancel();
    TestButtonHoldLatchAndReleaseAll();
    TestHudLayoutBoundsAndMirroring();

    if (g_failures > 0) {
        std::cerr << g_failures << " test assertion(s) failed.\n";
        return 1;
    }
    std::cout << "All TouchPath core tests passed.\n";
    return 0;
}
