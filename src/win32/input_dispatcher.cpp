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

#include "win32/input_dispatcher.hpp"
#include "win32/com_ptr.hpp"

#include <objbase.h>
#include <shellapi.h>

#include <type_traits>
#include <variant>
#include <vector>

namespace touchpath::win32 {

namespace {

// Undocumented Windows 10/11 Shell Touch Keyboard COM interface used by Explorer.
// CLSID_UIHostNoLaunch: {4CE576FA-83DC-4F88-951C-9D0782B4E376}
constexpr CLSID kClsidUIHostNoLaunch = {
    0x4CE576FA, 0x83DC, 0x4F88, {0x95, 0x1C, 0x9D, 0x07, 0x82, 0xB4, 0xE3, 0x76}};

// IID_ITipInvocation: {37C994E7-432B-4834-A2F7-DCE1F13B834B}
constexpr IID kIidITipInvocation = {
    0x37C994E7, 0x432B, 0x4834, {0xA2, 0xF7, 0xDC, 0xE1, 0xF1, 0x3B, 0x83, 0x4B}};

struct ITipInvocation : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Toggle(HWND hwnd) = 0;
};

DWORD ButtonFlag(MouseButton button, bool down) noexcept {
    switch (button) {
        case MouseButton::Left: return down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        case MouseButton::Right: return down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
        case MouseButton::Middle: return down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
    }
    return 0;
}

bool IsExtendedKey(uint16_t vk_code) noexcept {
    switch (vk_code) {
        case VK_RCONTROL:
        case VK_RMENU:
        case VK_INSERT:
        case VK_DELETE:
        case VK_HOME:
        case VK_END:
        case VK_PRIOR:
        case VK_NEXT:
        case VK_LEFT:
        case VK_UP:
        case VK_RIGHT:
        case VK_DOWN:
        case VK_DIVIDE:
        case VK_NUMLOCK:
            return true;
        default:
            return false;
    }
}

void LaunchTabTipFallback() {
    wchar_t common_files[MAX_PATH] = {};
    const DWORD len = GetEnvironmentVariableW(L"CommonProgramFiles", common_files, MAX_PATH);
    std::wstring path = (len > 0 && len < MAX_PATH)
                            ? std::wstring(common_files)
                            : std::wstring(L"C:\\Program Files\\Common Files");
    path += L"\\microsoft shared\\ink\\TabTip.exe";
    ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

}  // namespace

InputDispatcher::~InputDispatcher() {
    ReleaseAll();
}

void InputDispatcher::SetMouseHooks(std::function<void()> before_mouse,
                                    std::function<void()> after_mouse_move) {
    before_mouse_ = std::move(before_mouse);
    after_mouse_move_ = std::move(after_mouse_move);
}

void InputDispatcher::Dispatch(const Action& action) {
    std::visit(
        [this](const auto& a) {
            using T = std::decay_t<decltype(a)>;
            if constexpr (std::is_same_v<T, MoveRelativeAction>) {
                SendMouseMoveRelative(a.dx, a.dy);
            } else if constexpr (std::is_same_v<T, MouseDownAction>) {
                SendMouseButton(a.button, true);
            } else if constexpr (std::is_same_v<T, MouseUpAction>) {
                SendMouseButton(a.button, false);
            } else if constexpr (std::is_same_v<T, MouseClickAction>) {
                SendMouseClick(a.button);
            } else if constexpr (std::is_same_v<T, MouseWheelAction>) {
                SendMouseWheel(a.delta);
            } else if constexpr (std::is_same_v<T, KeyDownAction>) {
                SendKey(a.vk, true);
            } else if constexpr (std::is_same_v<T, KeyUpAction>) {
                SendKey(a.vk, false);
            } else if constexpr (std::is_same_v<T, KeyTapAction>) {
                SendKey(a.vk, true);
                SendKey(a.vk, false);
            } else if constexpr (std::is_same_v<T, ToggleTouchKeyboardAction>) {
                ToggleTouchKeyboard();
            }
        },
        action);
}

void InputDispatcher::SendMouseMoveRelative(int32_t dx, int32_t dy) {
    if (dx == 0 && dy == 0) return;

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_MOVE_NOCOALESCE;
    input.mi.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    SendInput(1, &input, sizeof(INPUT));

    if (after_mouse_move_) {
        after_mouse_move_();
    }
}

void InputDispatcher::SendMouseButton(MouseButton button, bool down) {
    const size_t idx = static_cast<size_t>(button);
    if (idx >= held_buttons_.size()) return;
    if (down == held_buttons_[idx]) return;

    if (before_mouse_) {
        before_mouse_();
    }

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = ButtonFlag(button, down);
    input.mi.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    SendInput(1, &input, sizeof(INPUT));
    held_buttons_[idx] = down;
}

void InputDispatcher::SendMouseClick(MouseButton button) {
    if (before_mouse_) {
        before_mouse_();
    }

    INPUT inputs[2]{};
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dwFlags = ButtonFlag(button, true);
    inputs[0].mi.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = ButtonFlag(button, false);
    inputs[1].mi.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    SendInput(2, inputs, sizeof(INPUT));
}

void InputDispatcher::SendMouseWheel(int32_t delta) {
    if (delta == 0) return;
    if (before_mouse_) {
        before_mouse_();
    }

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    input.mi.mouseData = static_cast<DWORD>(delta);
    input.mi.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    SendInput(1, &input, sizeof(INPUT));
}

void InputDispatcher::SendKey(uint16_t vk_code, bool down) {
    if (vk_code == 0) return;

    if (down) {
        if (held_keys_.contains(vk_code)) return;
        held_keys_.insert(vk_code);
    } else {
        if (!held_keys_.contains(vk_code)) return;
        held_keys_.erase(vk_code);
    }

    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vk_code;
    input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk_code, MAPVK_VK_TO_VSC));
    input.ki.dwFlags = (down ? 0u : KEYEVENTF_KEYUP) | (IsExtendedKey(vk_code) ? KEYEVENTF_EXTENDEDKEY : 0u);
    input.ki.dwExtraInfo = static_cast<ULONG_PTR>(kInjectedExtraInfo);

    SendInput(1, &input, sizeof(INPUT));
}

void InputDispatcher::ReleaseAll() {
    for (size_t i = 0; i < held_buttons_.size(); ++i) {
        if (held_buttons_[i]) {
            SendMouseButton(static_cast<MouseButton>(i), false);
        }
    }

    if (!held_keys_.empty()) {
        std::vector<uint16_t> keys(held_keys_.begin(), held_keys_.end());
        for (uint16_t vk_code : keys) {
            SendKey(vk_code, false);
        }
    }
}

void InputDispatcher::ToggleTouchKeyboard() {
    ComPtr<ITipInvocation> tip;
    HRESULT hr = CoCreateInstance(
        kClsidUIHostNoLaunch,
        nullptr,
        CLSCTX_INPROC_HANDLER | CLSCTX_LOCAL_SERVER,
        kIidITipInvocation,
        reinterpret_cast<void**>(tip.Put()));

    if (SUCCEEDED(hr) && tip) {
        hr = tip->Toggle(GetDesktopWindow());
        if (SUCCEEDED(hr)) return;
    }

    LaunchTabTipFallback();
}

}  // namespace touchpath::win32
