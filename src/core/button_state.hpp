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

#include "core/config.hpp"
#include "core/gesture_engine.hpp"
#include "core/types.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace touchpath {

enum class ButtonId : uint8_t {
    Shift = 0,
    Ctrl,
    Rmb,
    Mmb,
    LmbDrag,
    Esc,
    Space,
    DialogueToggle,
    Dialogue1,
    Dialogue2,
    Dialogue3,
    Dialogue4,
    Dialogue5,
    TouchKeyboard,
    PadMode,
    Collapse,
    Custom0,
    Custom1,
    Custom2,
    Custom3,
    Custom4,
    Custom5,
    Custom6,
    Custom7,
    Count,
};

struct ButtonVisualState {
    bool pressed = false;
    bool latched = false;
};

class ButtonStateManager {
public:
    explicit ButtonStateManager(const Config& config = {});

    void UpdateConfig(const Config& config);

    void OnButtonDown(ButtonId id, uint32_t pointer_id, uint64_t time_ms, std::vector<Action>& out);
    void OnButtonUp(uint32_t pointer_id, uint64_t time_ms, std::vector<Action>& out);
    void OnPointerCancel(uint32_t pointer_id, std::vector<Action>& out);

    // Marks any currently held modifier as having been used as a chord (hold + action),
    // preventing it from latching when released quickly.
    void NotifyExternalActivity();

    // Guarantees every held keyboard modifier and momentary key emits KeyUp.
    void ReleaseAll(std::vector<Action>& out);

    ButtonVisualState VisualState(ButtonId id) const noexcept;
    ActiveModifiers GetActiveModifiers() const noexcept;
    std::optional<ButtonId> ButtonForPointer(uint32_t pointer_id) const noexcept;
    bool AnyKeyEmittedDown() const noexcept;

private:
    struct Slot {
        bool pressed = false;
        bool latched = false;
        bool was_latched_on_press = false;
        bool used_in_chord = false;
        bool key_emitted_down = false;
        uint32_t pointer_id = 0;
        uint64_t press_time_ms = 0;
    };

    static bool IsModifier(ButtonId id) noexcept;
    uint16_t KeyCodeFor(ButtonId id) const noexcept;
    static size_t Index(ButtonId id) noexcept { return static_cast<size_t>(id); }

    Config config_;
    std::array<Slot, static_cast<size_t>(ButtonId::Count)> slots_{};
};

}  // namespace touchpath
