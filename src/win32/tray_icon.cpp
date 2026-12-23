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

#include "win32/tray_icon.hpp"

#include <shellapi.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace touchpath::win32 {

namespace {

constexpr wchar_t kTrayClassName[] = L"TouchPathTrayOwnerClass";
constexpr UINT kTrayCallbackMsg = WM_APP + 101;
constexpr UINT kTrayIconId = 1;

enum MenuCmd : UINT {
    kCmdPadDocked = 1001,
    kCmdPadFullscreen = 1002,
    kCmdPadOff = 1003,
    kCmdAttachAuto = 1010,
    kCmdAttachAlways = 1011,
    kCmdLeftHanded = 1020,
    kCmdToggleCollapse = 1021,
    kCmdReloadConfig = 1030,
    kCmdOpenConfigDir = 1031,
    kCmdExit = 1099,
};

}  // namespace

TrayIcon::~TrayIcon() {
    Destroy();
}

bool TrayIcon::Create(HINSTANCE instance, TrayCallbacks callbacks) {
    callbacks_ = std::move(callbacks);
    taskbar_created_msg_ = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = StaticWndProc;
    wc.hInstance = instance;
    wc.lpszClassName = kTrayClassName;
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(
        0,
        kTrayClassName,
        L"TouchPath Tray",
        WS_OVERLAPPED,
        0,
        0,
        0,
        0,
        nullptr,
        nullptr,
        instance,
        this);
    if (!hwnd_) return false;

    icon_ = CreateProgrammaticIcon();
    ReAddNotifyIcon();
    return icon_added_;
}

void TrayIcon::Destroy() {
    if (icon_added_ && hwnd_ != nullptr) {
        NOTIFYICONDATAW nid{};
        nid.cbSize = sizeof(nid);
        nid.hWnd = hwnd_;
        nid.uID = kTrayIconId;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        icon_added_ = false;
    }
    if (icon_ != nullptr) {
        DestroyIcon(icon_);
        icon_ = nullptr;
    }
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

void TrayIcon::ReAddNotifyIcon() {
    if (!hwnd_) return;

    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = kTrayCallbackMsg;
    nid.hIcon = icon_;
    constexpr wchar_t kTip[] = L"TouchPath - Tablet Companion";
    std::copy_n(kTip, std::min(std::size(kTip), std::size(nid.szTip) - 1), nid.szTip);
    nid.szTip[std::size(nid.szTip) - 1] = L'\0';

    icon_added_ = (Shell_NotifyIconW(NIM_ADD, &nid) != FALSE);
}

// Generates a crisp 32x32 flat geometric icon (slate tile + warm amber touch ring).
HICON TrayIcon::CreateProgrammaticIcon() {
    constexpr int kSize = 32;
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = kSize;
    bi.bV5Height = -kSize;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* bits = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP color_bmp = CreateDIBSection(
        hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!color_bmp || !bits) return LoadIconW(nullptr, IDI_APPLICATION);

    auto* px = static_cast<uint32_t*>(bits);
    constexpr float kCenter = 15.5f;
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            const float dx = static_cast<float>(x) - kCenter;
            const float dy = static_cast<float>(y) - kCenter;
            const float dist = std::hypot(dx, dy);

            // Rounded square background (radius 6, inset 2)
            const float rx = std::max(0.0f, std::abs(dx) - 8.5f);
            const float ry = std::max(0.0f, std::abs(dy) - 8.5f);
            const float corner = std::hypot(rx, ry);

            uint32_t color = 0x00000000u;
            if (corner <= 5.5f) {
                if (corner >= 4.3f) {
                    color = 0xFF3A424Eu;  // Slate border
                } else {
                    color = 0xFF14161Au;  // Slate fill
                }
                // Warm amber ring + center dot
                if ((dist >= 5.2f && dist <= 7.8f) || dist <= 2.3f) {
                    color = 0xFFD99B26u;
                }
            }
            px[y * kSize + x] = color;
        }
    }

    HBITMAP mask_bmp = CreateBitmap(kSize, kSize, 1, 1, nullptr);
    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmMask = mask_bmp;
    ii.hbmColor = color_bmp;
    HICON icon = CreateIconIndirect(&ii);

    DeleteObject(color_bmp);
    DeleteObject(mask_bmp);
    return icon ? icon : LoadIconW(nullptr, IDI_APPLICATION);
}

void TrayIcon::ShowContextMenu() {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    const PadMode pad_mode = callbacks_.get_pad_mode ? callbacks_.get_pad_mode() : PadMode::Docked;
    const AttachMode attach =
        callbacks_.get_attach_mode ? callbacks_.get_attach_mode() : AttachMode::AutoTarget;
    const bool left_handed = callbacks_.get_left_handed && callbacks_.get_left_handed();
    const bool collapsed = callbacks_.get_collapsed && callbacks_.get_collapsed();

    AppendMenuW(menu, MF_STRING | (pad_mode == PadMode::Docked ? MF_CHECKED : 0), kCmdPadDocked,
                L"Trackpad: Docked");
    AppendMenuW(menu, MF_STRING | (pad_mode == PadMode::Fullscreen ? MF_CHECKED : 0),
                kCmdPadFullscreen, L"Trackpad: Fullscreen");
    AppendMenuW(menu, MF_STRING | (pad_mode == PadMode::Off ? MF_CHECKED : 0), kCmdPadOff,
                L"Trackpad: Off (Rails Only)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (attach == AttachMode::AutoTarget ? MF_CHECKED : 0),
                kCmdAttachAuto, L"Attach: Auto (RuneLite)");
    AppendMenuW(menu, MF_STRING | (attach == AttachMode::AlwaysVisible ? MF_CHECKED : 0),
                kCmdAttachAlways, L"Attach: Always Visible");
    AppendMenuW(menu, MF_STRING | (left_handed ? MF_CHECKED : 0), kCmdLeftHanded,
                L"Left-Handed Layout");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdToggleCollapse,
                collapsed ? L"Expand Edge Rails" : L"Collapse Edge Rails");
    AppendMenuW(menu, MF_STRING, kCmdReloadConfig, L"Reload config.ini");
    AppendMenuW(menu, MF_STRING, kCmdOpenConfigDir, L"Open Config Folder");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdExit, L"Exit TouchPath");

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);
    const UINT cmd = static_cast<UINT>(TrackPopupMenuEx(
        menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, hwnd_, nullptr));
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);

    if (cmd != 0) {
        HandleCommand(cmd);
    }
}

void TrayIcon::HandleCommand(UINT cmd_id) {
    switch (cmd_id) {
        case kCmdPadDocked:
            if (callbacks_.on_set_pad_mode) callbacks_.on_set_pad_mode(PadMode::Docked);
            break;
        case kCmdPadFullscreen:
            if (callbacks_.on_set_pad_mode) callbacks_.on_set_pad_mode(PadMode::Fullscreen);
            break;
        case kCmdPadOff:
            if (callbacks_.on_set_pad_mode) callbacks_.on_set_pad_mode(PadMode::Off);
            break;
        case kCmdAttachAuto:
            if (callbacks_.on_set_attach_mode) callbacks_.on_set_attach_mode(AttachMode::AutoTarget);
            break;
        case kCmdAttachAlways:
            if (callbacks_.on_set_attach_mode) {
                callbacks_.on_set_attach_mode(AttachMode::AlwaysVisible);
            }
            break;
        case kCmdLeftHanded:
            if (callbacks_.on_toggle_left_handed) callbacks_.on_toggle_left_handed();
            break;
        case kCmdToggleCollapse:
            if (callbacks_.on_toggle_collapse) callbacks_.on_toggle_collapse();
            break;
        case kCmdReloadConfig:
            if (callbacks_.on_reload_config) callbacks_.on_reload_config();
            break;
        case kCmdOpenConfigDir:
            if (callbacks_.on_open_config_dir) callbacks_.on_open_config_dir();
            break;
        case kCmdExit:
            if (callbacks_.on_exit) callbacks_.on_exit();
            break;
        default:
            break;
    }
}

LRESULT CALLBACK TrayIcon::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    TrayIcon* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lp);
        self = static_cast<TrayIcon*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<TrayIcon*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->WndProc(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT TrayIcon::WndProc(UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == kTrayCallbackMsg) {
        if (lp == WM_RBUTTONUP || lp == WM_LBUTTONUP || lp == WM_CONTEXTMENU) {
            ShowContextMenu();
            return 0;
        }
    } else if (taskbar_created_msg_ != 0 && msg == taskbar_created_msg_) {
        ReAddNotifyIcon();
        return 0;
    } else if (msg == WM_DISPLAYCHANGE) {
        if (callbacks_.on_display_change) callbacks_.on_display_change();
        return 0;
    } else if (msg == WM_ENDSESSION) {
        if (callbacks_.on_exit) callbacks_.on_exit();
        return 0;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

}  // namespace touchpath::win32
