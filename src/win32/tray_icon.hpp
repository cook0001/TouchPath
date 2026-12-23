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

struct TrayCallbacks {
    std::function<void(PadMode)> on_set_pad_mode;
    std::function<void(AttachMode)> on_set_attach_mode;
    std::function<void()> on_toggle_left_handed;
    std::function<void()> on_toggle_collapse;
    std::function<void()> on_reload_config;
    std::function<void()> on_open_config_dir;
    std::function<void()> on_display_change;
    std::function<void()> on_exit;

    std::function<PadMode()> get_pad_mode;
    std::function<AttachMode()> get_attach_mode;
    std::function<bool()> get_left_handed;
    std::function<bool()> get_collapsed;
};

class TrayIcon {
public:
    TrayIcon() = default;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    bool Create(HINSTANCE instance, TrayCallbacks callbacks);
    void Destroy();

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);

    HICON CreateProgrammaticIcon();
    void ShowContextMenu();
    void HandleCommand(UINT cmd_id);
    void ReAddNotifyIcon();

    TrayCallbacks callbacks_;
    HWND hwnd_ = nullptr;
    HICON icon_ = nullptr;
    UINT taskbar_created_msg_ = 0;
    bool icon_added_ = false;
};

}  // namespace touchpath::win32
