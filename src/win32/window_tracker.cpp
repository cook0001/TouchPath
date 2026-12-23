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

#include "win32/window_tracker.hpp"

#include <dwmapi.h>

#include <algorithm>
#include <cwctype>
#include <iterator>
#include <string>

namespace touchpath::win32 {

WindowTracker* WindowTracker::s_instance_ = nullptr;

namespace {

bool EqualsIgnoreCase(std::wstring_view a, std::wstring_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::towlower(a[i]) != std::towlower(b[i])) return false;
    }
    return true;
}

bool StartsWithIgnoreCase(std::wstring_view text, std::wstring_view prefix) noexcept {
    if (prefix.empty() || text.size() < prefix.size()) return false;
    return EqualsIgnoreCase(text.substr(0, prefix.size()), prefix);
}

std::wstring GetProcessBaseName(DWORD pid) {
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return {};

    wchar_t buf[MAX_PATH * 2] = {};
    DWORD size = static_cast<DWORD>(std::size(buf));
    std::wstring name;
    if (QueryFullProcessImageNameW(proc, 0, buf, &size) && size > 0) {
        std::wstring_view full(buf, size);
        const size_t slash = full.find_last_of(L"\\/");
        name = (slash == std::wstring_view::npos) ? std::wstring(full)
                                                  : std::wstring(full.substr(slash + 1));
    }
    CloseHandle(proc);
    return name;
}

bool GetTrueWindowBounds(HWND hwnd, RECT& out) noexcept {
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &out, sizeof(out)))) {
        return true;
    }
    return GetWindowRect(hwnd, &out) != FALSE;
}

bool RectsEqual(const RECT& a, const RECT& b) noexcept {
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

}  // namespace

WindowTracker::~WindowTracker() {
    Stop();
}

bool WindowTracker::Start(const Config& cfg, StateCallback callback) {
    Stop();
    config_ = cfg;
    callback_ = std::move(callback);
    s_instance_ = this;

    const DWORD flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS;
    hook_foreground_ = SetWinEventHook(
        EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, WinEventProc, 0, 0, flags);
    hook_location_ = SetWinEventHook(
        EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, WinEventProc, 0, 0, flags);
    hook_minimize_ = SetWinEventHook(
        EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND, nullptr, WinEventProc, 0, 0, flags);
    hook_destroy_ = SetWinEventHook(
        EVENT_OBJECT_DESTROY, EVENT_OBJECT_DESTROY, nullptr, WinEventProc, 0, 0, flags);

    RefreshNow();
    return hook_foreground_ != nullptr;
}

void WindowTracker::Stop() {
    auto unhook = [](HWINEVENTHOOK& h) {
        if (h != nullptr) {
            UnhookWinEvent(h);
            h = nullptr;
        }
    };
    unhook(hook_foreground_);
    unhook(hook_location_);
    unhook(hook_minimize_);
    unhook(hook_destroy_);
    if (s_instance_ == this) {
        s_instance_ = nullptr;
    }
}

void WindowTracker::UpdateConfig(const Config& cfg) {
    config_ = cfg;
    RefreshNow();
}

void WindowTracker::RefreshNow() {
    PublishIfChanged(ComputeState());
}

void CALLBACK WindowTracker::WinEventProc(HWINEVENTHOOK /*hook*/, DWORD event, HWND hwnd,
                                          LONG id_object, LONG id_child, DWORD /*event_thread*/,
                                          DWORD /*event_time*/) {
    if (id_object != OBJID_WINDOW || id_child != CHILDID_SELF) return;
    if (s_instance_ != nullptr) {
        s_instance_->HandleEvent(event, hwnd);
    }
}

void WindowTracker::HandleEvent(DWORD event, HWND hwnd) {
    if (event == EVENT_OBJECT_LOCATIONCHANGE) {
        if (config_.attach_mode == AttachMode::AutoTarget && hwnd != state_.target_hwnd) {
            return;
        }
        if (config_.attach_mode == AttachMode::AlwaysVisible) {
            return;
        }
    }

    if (event == EVENT_OBJECT_DESTROY && hwnd != state_.target_hwnd) {
        return;
    }

    PublishIfChanged(ComputeState());
}

bool WindowTracker::MatchesTarget(HWND hwnd) const {
    if (hwnd == nullptr || !IsWindow(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd)) {
        return false;
    }

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0 || pid == GetCurrentProcessId()) return false;

    const std::wstring proc_name = GetProcessBaseName(pid);
    if (!proc_name.empty()) {
        for (const std::string& pattern : config_.target_processes) {
            if (EqualsIgnoreCase(proc_name, Utf8ToWide(pattern))) {
                return true;
            }
        }
    }

    wchar_t title[256] = {};
    const int title_len = GetWindowTextW(hwnd, title, static_cast<int>(std::size(title)));
    if (title_len > 0) {
        const std::wstring_view title_view(title, static_cast<size_t>(title_len));
        for (const std::string& prefix : config_.target_title_prefixes) {
            if (StartsWithIgnoreCase(title_view, Utf8ToWide(prefix))) {
                return true;
            }
        }
    }

    return false;
}

TargetState WindowTracker::ComputeState() const {
    TargetState next{};
    HWND fg = GetForegroundWindow();

    if (config_.attach_mode == AttachMode::AlwaysVisible) {
        HMONITOR mon = (fg != nullptr)
                           ? MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST)
                           : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(mon, &mi)) {
            next.visible = true;
            next.target_hwnd = fg;
            next.bounds = mi.rcWork;
        }
        return next;
    }

    if (!MatchesTarget(fg)) {
        return next;
    }

    RECT bounds{};
    if (!GetTrueWindowBounds(fg, bounds)) {
        return next;
    }
    if (bounds.right - bounds.left < 160 || bounds.bottom - bounds.top < 160) {
        return next;
    }

    next.visible = true;
    next.target_hwnd = fg;
    next.bounds = bounds;
    return next;
}

void WindowTracker::PublishIfChanged(const TargetState& next) {
    const bool changed = (next.visible != state_.visible) ||
                         (next.target_hwnd != state_.target_hwnd) ||
                         !RectsEqual(next.bounds, state_.bounds);
    if (!changed) return;

    state_ = next;
    if (callback_) {
        callback_(state_);
    }
}

}  // namespace touchpath::win32
