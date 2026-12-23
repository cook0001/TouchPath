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

#include <array>
#include <cstdint>
#include <functional>
#include <unordered_set>

namespace touchpath::win32 {

class InputDispatcher {
public:
    InputDispatcher() = default;
    ~InputDispatcher();

    InputDispatcher(const InputDispatcher&) = delete;
    InputDispatcher& operator=(const InputDispatcher&) = delete;

    void SetMouseHooks(std::function<void()> before_mouse, std::function<void()> after_mouse_move);

    void Dispatch(const Action& action);
    void ReleaseAll();
    void ToggleTouchKeyboard();

private:
    void SendMouseMoveRelative(int32_t dx, int32_t dy);
    void SendMouseButton(MouseButton button, bool down);
    void SendMouseClick(MouseButton button);
    void SendMouseWheel(int32_t delta);
    void SendKey(uint16_t vk_code, bool down);

    std::unordered_set<uint16_t> held_keys_;
    std::array<bool, 3> held_buttons_{false, false, false};

    std::function<void()> before_mouse_;
    std::function<void()> after_mouse_move_;
};

}  // namespace touchpath::win32
