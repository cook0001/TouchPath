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

#include "win32/trackpad_window.hpp"

#include <algorithm>
#include <cmath>

namespace touchpath::win32 {

namespace {

constexpr wchar_t kTrackpadClassName[] = L"TouchPathFullPadWindowClass";
constexpr ULONG_PTR kMiWpSignatureMask = 0xFFFFFF00u;
constexpr ULONG_PTR kMiWpSignature = 0xFF515700u;

uint64_t PointerTimeMs(const POINTER_INFO& pi) noexcept {
    if (pi.dwTime != 0) return static_cast<uint64_t>(pi.dwTime);
    return GetTickCount64();
}

}  // namespace

TrackpadWindow::TrackpadWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine)
    : buttons_(buttons), gesture_engine_(gesture_engine) {}

TrackpadWindow::~TrackpadWindow() {
    Destroy();
}

bool TrackpadWindow::Create(HINSTANCE instance, TrackpadCallbacks callbacks) {
    callbacks_ = std::move(callbacks);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = StaticWndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = kTrackpadClassName;
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        kTrackpadClassName,
        L"TouchPath Trackpad Surface",
        WS_POPUP,
        0,
        0,
        1,
        1,
        nullptr,
        nullptr,
        instance,
        this);
    if (!hwnd_) return false;

    // Alpha = 1/255: visually imperceptible while still hit-testing WM_POINTER contacts.
    SetLayeredWindowAttributes(hwnd_, 0, 1, LWA_ALPHA);
    DisableTouchFeedback(hwnd_);
    dpi_ = GetWindowDpiSafe(hwnd_);
    return true;
}

void TrackpadWindow::Destroy() {
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    visible_ = false;
}

void TrackpadWindow::SetBounds(const RECT& target_bounds, float top_inset_dip,
                               HWND insert_after_hwnd) {
    if (!hwnd_) return;
    dpi_ = GetMonitorDpiForRect(target_bounds);

    const int inset_px = static_cast<int>(std::lround(top_inset_dip * (dpi_ / 96.0f)));
    bounds_ = target_bounds;
    bounds_.top = std::min(bounds_.bottom - 1, bounds_.top + inset_px);

    const int w = std::max(1, static_cast<int>(bounds_.right - bounds_.left));
    const int h = std::max(1, static_cast<int>(bounds_.bottom - bounds_.top));

    HWND z_after = (insert_after_hwnd != nullptr) ? insert_after_hwnd : HWND_TOPMOST;
    SetWindowPos(hwnd_, z_after, bounds_.left, bounds_.top, w, h, SWP_NOACTIVATE);

    last_cutout_x_ = -99999;
    last_cutout_y_ = -99999;
    if (visible_) {
        SyncCursorCutout();
    }
}

void TrackpadWindow::Show(HWND insert_after_hwnd) {
    if (!hwnd_) return;
    visible_ = true;
    last_cutout_x_ = -99999;
    last_cutout_y_ = -99999;
    ShowWindow(hwnd_, SW_SHOWNA);
    HWND z_after = (insert_after_hwnd != nullptr) ? insert_after_hwnd : HWND_TOPMOST;
    SetWindowPos(hwnd_, z_after, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
    SyncCursorCutout();
}

void TrackpadWindow::Hide() {
    if (!hwnd_) return;
    visible_ = false;
    ShowWindow(hwnd_, SW_HIDE);
}

void TrackpadWindow::SyncCursorCutout() {
    if (!hwnd_ || !visible_) return;

    const int w = bounds_.right - bounds_.left;
    const int h = bounds_.bottom - bounds_.top;
    if (w <= 0 || h <= 0) return;

    POINT cursor{};
    if (!GetCursorPos(&cursor)) return;

    const int lx = cursor.x - bounds_.left;
    const int ly = cursor.y - bounds_.top;
    if (lx == last_cutout_x_ && ly == last_cutout_y_) return;

    last_cutout_x_ = lx;
    last_cutout_y_ = ly;

    if (lx < -2 || ly < -2 || lx >= w + 2 || ly >= h + 2) {
        SetWindowRgn(hwnd_, nullptr, FALSE);
        return;
    }

    HRGN full = CreateRectRgn(0, 0, w, h);
    HRGN hole = CreateRectRgn(lx - 2, ly - 2, lx + 3, ly + 3);
    if (full && hole) {
        CombineRgn(full, full, hole, RGN_DIFF);
        DeleteObject(hole);
        // SetWindowRgn takes ownership of `full` on success.
        if (SetWindowRgn(hwnd_, full, FALSE) == 0) {
            DeleteObject(full);
        }
    } else {
        if (full) DeleteObject(full);
        if (hole) DeleteObject(hole);
    }
}

Vec2 TrackpadWindow::ScreenPixelToLocalDip(POINT pt) const noexcept {
    const float scale = 96.0f / dpi_;
    return {
        static_cast<float>(pt.x - bounds_.left) * scale,
        static_cast<float>(pt.y - bounds_.top) * scale,
    };
}

LRESULT CALLBACK TrackpadWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    TrackpadWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lp);
        self = static_cast<TrackpadWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<TrackpadWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->WndProc(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT TrackpadWindow::WndProc(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_POINTERACTIVATE:
            return PA_NOACTIVATE;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd_, &ps);
            FillRect(hdc, &ps.rcPaint, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
            EndPaint(hwnd_, &ps);
            return 0;
        }

        case WM_DPICHANGED: {
            dpi_ = static_cast<float>(HIWORD(wp));
            if (dpi_ <= 0.0f) dpi_ = 96.0f;
            return 0;
        }

        case WM_MOUSEMOVE: {
            // If a rapid relative cursor move landed outside the old 5x5 cutout,
            // shift the cutout to the new cursor position so RuneLite receives hover.
            SyncCursorCutout();
            return 0;
        }

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN: {
            const ULONG_PTR extra = static_cast<ULONG_PTR>(GetMessageExtraInfo());
            const bool is_ours = (extra == static_cast<ULONG_PTR>(kInjectedExtraInfo));
            const bool is_touch_or_pen = ((extra & kMiWpSignatureMask) == kMiWpSignature);
            if (!is_ours && !is_touch_or_pen && callbacks_.on_non_touch_detected) {
                callbacks_.on_non_touch_detected();
            }
            return 0;
        }

        case WM_POINTERDOWN: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            if (!GetPointerInfo(pointer_id, &pi)) return 0;

            if (pi.pointerType == PT_PEN) {
                if (callbacks_.on_non_touch_detected) {
                    callbacks_.on_non_touch_detected();
                }
                return 0;
            }
            if (pi.pointerType != PT_TOUCH) return 0;

            buttons_.NotifyExternalActivity();
            action_scratch_.clear();
            gesture_engine_.OnPointerDown(
                PointerSample{pointer_id, ScreenPixelToLocalDip(pi.ptPixelLocation), PointerTimeMs(pi)},
                buttons_.GetActiveModifiers(),
                action_scratch_);
            if (callbacks_.on_actions && !action_scratch_.empty()) {
                callbacks_.on_actions(action_scratch_);
            }
            return 0;
        }

        case WM_POINTERUPDATE: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            if (!GetPointerInfo(pointer_id, &pi) || pi.pointerType != PT_TOUCH) return 0;

            action_scratch_.clear();
            gesture_engine_.OnPointerMove(
                PointerSample{pointer_id, ScreenPixelToLocalDip(pi.ptPixelLocation), PointerTimeMs(pi)},
                buttons_.GetActiveModifiers(),
                action_scratch_);
            if (callbacks_.on_actions && !action_scratch_.empty()) {
                callbacks_.on_actions(action_scratch_);
            }
            return 0;
        }

        case WM_POINTERUP:
        case WM_POINTERCAPTURECHANGED: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            const bool have_info = GetPointerInfo(pointer_id, &pi) != FALSE;
            if (have_info && pi.pointerType != PT_TOUCH) return 0;
            if (!have_info) {
                pi.dwTime = static_cast<DWORD>(GetTickCount64());
            }

            action_scratch_.clear();
            if (msg == WM_POINTERCAPTURECHANGED) {
                gesture_engine_.OnPointerCancel(pointer_id, action_scratch_);
            } else {
                gesture_engine_.OnPointerUp(
                    PointerSample{pointer_id, ScreenPixelToLocalDip(pi.ptPixelLocation), PointerTimeMs(pi)},
                    buttons_.GetActiveModifiers(),
                    action_scratch_);
            }
            if (callbacks_.on_actions && !action_scratch_.empty()) {
                callbacks_.on_actions(action_scratch_);
            }
            return 0;
        }

        case WM_CANCELMODE: {
            action_scratch_.clear();
            gesture_engine_.Reset(action_scratch_);
            if (callbacks_.on_actions && !action_scratch_.empty()) {
                callbacks_.on_actions(action_scratch_);
            }
            return 0;
        }

        default:
            return DefWindowProcW(hwnd_, msg, wp, lp);
    }
}

}  // namespace touchpath::win32
