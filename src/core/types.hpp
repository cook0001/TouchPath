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

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

namespace touchpath {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2 operator+(Vec2 rhs) const noexcept { return {x + rhs.x, y + rhs.y}; }
    constexpr Vec2 operator-(Vec2 rhs) const noexcept { return {x - rhs.x, y - rhs.y}; }
    constexpr Vec2 operator*(float s) const noexcept { return {x * s, y * s}; }
};

struct Rect {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;

    constexpr float Width() const noexcept { return right - left; }
    constexpr float Height() const noexcept { return bottom - top; }
    constexpr bool Empty() const noexcept { return right <= left || bottom <= top; }

    constexpr Vec2 Center() const noexcept {
        return {(left + right) * 0.5f, (top + bottom) * 0.5f};
    }

    constexpr bool Contains(Vec2 p) const noexcept {
        return p.x >= left && p.x < right && p.y >= top && p.y < bottom;
    }
};

enum class PadMode : uint8_t {
    Docked = 0,
    Fullscreen = 1,
    Off = 2,
};

enum class AttachMode : uint8_t {
    AutoTarget = 0,
    AlwaysVisible = 1,
};

enum class MouseButton : uint8_t {
    Left = 0,
    Right = 1,
    Middle = 2,
};

struct PointerSample {
    uint32_t id = 0;
    Vec2 pos{};
    uint64_t time_ms = 0;
};

struct MoveRelativeAction {
    int32_t dx = 0;
    int32_t dy = 0;
};

struct MouseDownAction {
    MouseButton button = MouseButton::Left;
};

struct MouseUpAction {
    MouseButton button = MouseButton::Left;
};

struct MouseClickAction {
    MouseButton button = MouseButton::Left;
};

struct MouseWheelAction {
    int32_t delta = 0;  // Multiples of 120 (WHEEL_DELTA)
};

struct KeyDownAction {
    uint16_t vk = 0;
};

struct KeyUpAction {
    uint16_t vk = 0;
};

struct KeyTapAction {
    uint16_t vk = 0;
};

struct ToggleTouchKeyboardAction {};
struct CyclePadModeAction {};
struct ToggleCollapseAction {};
struct ToggleDialogueStripAction {};

using Action = std::variant<
    MoveRelativeAction,
    MouseDownAction,
    MouseUpAction,
    MouseClickAction,
    MouseWheelAction,
    KeyDownAction,
    KeyUpAction,
    KeyTapAction,
    ToggleTouchKeyboardAction,
    CyclePadModeAction,
    ToggleCollapseAction,
    ToggleDialogueStripAction>;

namespace vk {
inline constexpr uint16_t kBack = 0x08;
inline constexpr uint16_t kTab = 0x09;
inline constexpr uint16_t kReturn = 0x0D;
inline constexpr uint16_t kEscape = 0x1B;
inline constexpr uint16_t kSpace = 0x20;
inline constexpr uint16_t kKey0 = 0x30;
inline constexpr uint16_t kKey1 = 0x31;
inline constexpr uint16_t kKey2 = 0x32;
inline constexpr uint16_t kKey3 = 0x33;
inline constexpr uint16_t kKey4 = 0x34;
inline constexpr uint16_t kKey5 = 0x35;
inline constexpr uint16_t kF1 = 0x70;
inline constexpr uint16_t kF2 = 0x71;
inline constexpr uint16_t kF3 = 0x72;
inline constexpr uint16_t kF4 = 0x73;
inline constexpr uint16_t kF5 = 0x74;
inline constexpr uint16_t kF6 = 0x75;
inline constexpr uint16_t kF7 = 0x76;
inline constexpr uint16_t kF8 = 0x77;
inline constexpr uint16_t kF9 = 0x78;
inline constexpr uint16_t kF10 = 0x79;
inline constexpr uint16_t kF11 = 0x7A;
inline constexpr uint16_t kF12 = 0x7B;
inline constexpr uint16_t kLShift = 0xA0;
inline constexpr uint16_t kLControl = 0xA2;
inline constexpr uint16_t kLAlt = 0xA4;
}  // namespace vk

// Custom SendInput dwExtraInfo tag ("TPAT") used to distinguish our own
// injected relative mouse events from physical mouse hardware input.
inline constexpr uintptr_t kInjectedExtraInfo = 0x54504154u;

inline constexpr int32_t kWheelDelta = 120;

uint16_t ParseKeyName(std::string_view name);
std::string FormatKeyName(uint16_t vk_code);
const char* PadModeLabel(PadMode mode) noexcept;
PadMode NextPadMode(PadMode mode) noexcept;

}  // namespace touchpath
