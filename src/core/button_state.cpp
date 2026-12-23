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

namespace touchpath {

ButtonStateManager::ButtonStateManager(const Config& config) : config_(config) {}

void ButtonStateManager::UpdateConfig(const Config& config) {
    config_ = config;
}

bool ButtonStateManager::IsModifier(ButtonId id) noexcept {
    switch (id) {
        case ButtonId::Shift:
        case ButtonId::Ctrl:
        case ButtonId::Rmb:
        case ButtonId::Mmb:
        case ButtonId::LmbDrag:
            return true;
        default:
            return false;
    }
}

uint16_t ButtonStateManager::KeyCodeFor(ButtonId id) const noexcept {
    switch (id) {
        case ButtonId::Shift: return vk::kLShift;
        case ButtonId::Ctrl: return vk::kLControl;
        case ButtonId::Esc: return vk::kEscape;
        case ButtonId::Space: return vk::kSpace;
        case ButtonId::Dialogue1: return vk::kKey1;
        case ButtonId::Dialogue2: return vk::kKey2;
        case ButtonId::Dialogue3: return vk::kKey3;
        case ButtonId::Dialogue4: return vk::kKey4;
        case ButtonId::Dialogue5: return vk::kKey5;
        case ButtonId::Custom0:
        case ButtonId::Custom1:
        case ButtonId::Custom2:
        case ButtonId::Custom3:
        case ButtonId::Custom4:
        case ButtonId::Custom5:
        case ButtonId::Custom6:
        case ButtonId::Custom7: {
            const size_t idx = static_cast<size_t>(id) - static_cast<size_t>(ButtonId::Custom0);
            if (idx < config_.custom_keys.size()) {
                return config_.custom_keys[idx].vk;
            }
            return 0;
        }
        default:
            return 0;
    }
}

void ButtonStateManager::NotifyExternalActivity() {
    for (size_t i = 0; i < slots_.size(); ++i) {
        const auto id = static_cast<ButtonId>(i);
        if (IsModifier(id) && slots_[i].pressed) {
            slots_[i].used_in_chord = true;
        }
    }
}

void ButtonStateManager::OnButtonDown(ButtonId id, uint32_t pointer_id, uint64_t time_ms,
                                      std::vector<Action>& out) {
    // Any non-modifier tap counts as chord usage for currently held modifiers.
    if (!IsModifier(id)) {
        NotifyExternalActivity();
    }

    Slot& s = slots_[Index(id)];
    if (s.pressed) return;

    s.pressed = true;
    s.pointer_id = pointer_id;
    s.press_time_ms = time_ms;
    s.used_in_chord = false;

    if (IsModifier(id)) {
        s.was_latched_on_press = s.latched;
        const uint16_t key = KeyCodeFor(id);
        if (key != 0 && !s.key_emitted_down) {
            s.key_emitted_down = true;
            out.push_back(KeyDownAction{key});
        }
        return;
    }

    const uint16_t key = KeyCodeFor(id);
    if (key != 0) {
        if (!s.key_emitted_down) {
            s.key_emitted_down = true;
            out.push_back(KeyDownAction{key});
        }
    }
}

void ButtonStateManager::OnButtonUp(uint32_t pointer_id, uint64_t time_ms,
                                    std::vector<Action>& out) {
    const auto maybe_id = ButtonForPointer(pointer_id);
    if (!maybe_id.has_value()) return;

    const ButtonId id = *maybe_id;
    Slot& s = slots_[Index(id)];
    s.pressed = false;
    s.pointer_id = 0;

    if (IsModifier(id)) {
        const uint64_t held_ms =
            (time_ms >= s.press_time_ms) ? (time_ms - s.press_time_ms) : 0;

        if (s.was_latched_on_press) {
            s.latched = false;
            s.was_latched_on_press = false;
            if (s.key_emitted_down) {
                s.key_emitted_down = false;
                out.push_back(KeyUpAction{KeyCodeFor(id)});
            }
        } else if (!s.used_in_chord && held_ms <= config_.modifier_latch_max_ms) {
            // Short standalone tap latches the modifier ON.
            s.latched = true;
        } else {
            // Held as a chord or held long: release immediately.
            s.latched = false;
            if (s.key_emitted_down) {
                s.key_emitted_down = false;
                out.push_back(KeyUpAction{KeyCodeFor(id)});
            }
        }
        return;
    }

    const uint16_t key = KeyCodeFor(id);
    if (key != 0) {
        if (s.key_emitted_down) {
            s.key_emitted_down = false;
            out.push_back(KeyUpAction{key});
        }
        return;
    }

    switch (id) {
        case ButtonId::TouchKeyboard:
            out.push_back(ToggleTouchKeyboardAction{});
            break;
        case ButtonId::PadMode:
            out.push_back(CyclePadModeAction{});
            break;
        case ButtonId::Collapse:
            out.push_back(ToggleCollapseAction{});
            break;
        case ButtonId::DialogueToggle:
            out.push_back(ToggleDialogueStripAction{});
            break;
        default:
            break;
    }
}

void ButtonStateManager::OnPointerCancel(uint32_t pointer_id, std::vector<Action>& out) {
    const auto maybe_id = ButtonForPointer(pointer_id);
    if (!maybe_id.has_value()) return;

    const ButtonId id = *maybe_id;
    Slot& s = slots_[Index(id)];
    s.pressed = false;
    s.pointer_id = 0;
    s.used_in_chord = false;

    if (!s.latched && s.key_emitted_down) {
        s.key_emitted_down = false;
        out.push_back(KeyUpAction{KeyCodeFor(id)});
    }
}

void ButtonStateManager::ReleaseAll(std::vector<Action>& out) {
    for (size_t i = 0; i < slots_.size(); ++i) {
        const auto id = static_cast<ButtonId>(i);
        Slot& s = slots_[i];
        if (s.key_emitted_down) {
            s.key_emitted_down = false;
            const uint16_t key = KeyCodeFor(id);
            if (key != 0) {
                out.push_back(KeyUpAction{key});
            }
        }
        s.pressed = false;
        s.latched = false;
        s.was_latched_on_press = false;
        s.used_in_chord = false;
        s.pointer_id = 0;
    }
}

ButtonVisualState ButtonStateManager::VisualState(ButtonId id) const noexcept {
    const Slot& s = slots_[Index(id)];
    return {s.pressed, s.latched};
}

ActiveModifiers ButtonStateManager::GetActiveModifiers() const noexcept {
    const auto is_on = [&](ButtonId id) {
        const Slot& s = slots_[Index(id)];
        return s.pressed || s.latched;
    };
    return ActiveModifiers{
        .rmb_active = is_on(ButtonId::Rmb),
        .mmb_active = is_on(ButtonId::Mmb),
        .lmb_drag_active = is_on(ButtonId::LmbDrag),
    };
}

std::optional<ButtonId> ButtonStateManager::ButtonForPointer(uint32_t pointer_id) const noexcept {
    if (pointer_id == 0) return std::nullopt;
    for (size_t i = 0; i < slots_.size(); ++i) {
        if (slots_[i].pressed && slots_[i].pointer_id == pointer_id) {
            return static_cast<ButtonId>(i);
        }
    }
    return std::nullopt;
}

bool ButtonStateManager::AnyKeyEmittedDown() const noexcept {
    for (const auto& s : slots_) {
        if (s.key_emitted_down) return true;
    }
    return false;
}

}  // namespace touchpath
