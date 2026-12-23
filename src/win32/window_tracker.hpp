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
#include "win32/com_ptr.hpp"

#include <functional>

namespace touchpath::win32 {

struct TargetState {
    bool visible = false;
    HWND target_hwnd = nullptr;
    RECT bounds{};  // Physical screen pixels
};

class WindowTracker {
public:
    using StateCallback = std::function<void(const TargetState&)>;

    WindowTracker() = default;
    ~WindowTracker();

    WindowTracker(const WindowTracker&) = delete;
    WindowTracker& operator=(const WindowTracker&) = delete;

    bool Start(const Config& cfg, StateCallback callback);
    void Stop();
    void UpdateConfig(const Config& cfg);
    void RefreshNow();

    const TargetState& CurrentState() const noexcept { return state_; }

private:
    static void CALLBACK WinEventProc(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG id_object,
                                      LONG id_child, DWORD event_thread, DWORD event_time);

    void HandleEvent(DWORD event, HWND hwnd);
    bool MatchesTarget(HWND hwnd) const;
    TargetState ComputeState() const;
    void PublishIfChanged(const TargetState& next);

    static WindowTracker* s_instance_;

    Config config_;
    StateCallback callback_;
    TargetState state_{};

    HWINEVENTHOOK hook_foreground_ = nullptr;
    HWINEVENTHOOK hook_location_ = nullptr;
    HWINEVENTHOOK hook_minimize_ = nullptr;
    HWINEVENTHOOK hook_destroy_ = nullptr;
};

}  // namespace touchpath::win32
