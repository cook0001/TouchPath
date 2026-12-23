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

#include "win32/hud_window.hpp"

#include <cmath>

namespace touchpath::win32 {

namespace {

constexpr wchar_t kHudClassName[] = L"TouchPathHudWindowClass";

uint64_t PointerTimeMs(const POINTER_INFO& pi) noexcept {
    if (pi.dwTime != 0) return static_cast<uint64_t>(pi.dwTime);
    return GetTickCount64();
}

}  // namespace

HudWindow::HudWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine)
    : buttons_(buttons), gesture_engine_(gesture_engine) {}

HudWindow::~HudWindow() {
    Destroy();
}

bool HudWindow::Create(HINSTANCE instance, HudCallbacks callbacks) {
    callbacks_ = std::move(callbacks);
    if (!renderer_.Initialize()) return false;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = StaticWndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kHudClassName;
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        kHudClassName,
        L"TouchPath HUD",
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

    DisableTouchFeedback(hwnd_);
    dpi_ = GetWindowDpiSafe(hwnd_);
    return true;
}

void HudWindow::Destroy() {
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    renderer_.Shutdown();
    ClearActivePointers();
}

void HudWindow::SetBoundsAndRedraw(const RECT& bounds, const Config& cfg, PadMode pad_mode,
                                   bool collapsed, bool dialogue_open) {
    bounds_ = bounds;
    dpi_ = GetMonitorDpiForRect(bounds);
    Redraw(cfg, pad_mode, collapsed, dialogue_open);
}

void HudWindow::Redraw(const Config& cfg, PadMode pad_mode, bool collapsed, bool dialogue_open) {
    if (!hwnd_) return;
    ++redraw_epoch_;
    cached_cfg_ = cfg;
    cached_pad_mode_ = pad_mode;
    cached_collapsed_ = collapsed;
    cached_dialogue_open_ = dialogue_open;

    const int pixel_w = bounds_.right - bounds_.left;
    const int pixel_h = bounds_.bottom - bounds_.top;
    if (pixel_w <= 0 || pixel_h <= 0) return;

    const float scale = 96.0f / dpi_;
    layout_ = ComputeHudLayout(
        static_cast<float>(pixel_w) * scale,
        static_cast<float>(pixel_h) * scale,
        cfg,
        pad_mode,
        collapsed,
        dialogue_open);

    renderer_.RenderAndPresent(
        hwnd_, bounds_.left, bounds_.top, pixel_w, pixel_h, dpi_, layout_, buttons_, cfg,
        dialogue_open);

    // Ensure HUD remains topmost without stealing focus.
    SetWindowPos(
        hwnd_, HWND_TOPMOST, bounds_.left, bounds_.top, pixel_w, pixel_h,
        SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
}

void HudWindow::Show() {
    if (!hwnd_) return;
    ShowWindow(hwnd_, SW_SHOWNA);
    SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
}

void HudWindow::Hide() {
    if (!hwnd_) return;
    ClearActivePointers();
    ShowWindow(hwnd_, SW_HIDE);
}

void HudWindow::ClearActivePointers() {
    dock_drag_pointer_id_ = 0;
    pad_pointers_.clear();
}

Vec2 HudWindow::ScreenPixelToLocalDip(POINT pt) const noexcept {
    const float scale = 96.0f / dpi_;
    return {
        static_cast<float>(pt.x - bounds_.left) * scale,
        static_cast<float>(pt.y - bounds_.top) * scale,
    };
}

LRESULT CALLBACK HudWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    HudWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lp);
        self = static_cast<HudWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<HudWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->WndProc(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT HudWindow::WndProc(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_POINTERACTIVATE:
            return PA_NOACTIVATE;

        case WM_ERASEBKGND:
            return 1;

        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
            return 0;

        case WM_DPICHANGED: {
            dpi_ = static_cast<float>(HIWORD(wp));
            if (dpi_ <= 0.0f) dpi_ = 96.0f;
            Redraw(cached_cfg_, cached_pad_mode_, cached_collapsed_, cached_dialogue_open_);
            return 0;
        }

        case WM_POINTERDOWN: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            if (GetPointerInfo(pointer_id, &pi) &&
                (pi.pointerType == PT_TOUCH || pi.pointerType == PT_PEN)) {
                HandlePointerDown(pointer_id, pi);
                return 0;
            }
            return 0;
        }

        case WM_POINTERUPDATE: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            if (GetPointerInfo(pointer_id, &pi) &&
                (pi.pointerType == PT_TOUCH || pi.pointerType == PT_PEN)) {
                HandlePointerUpdate(pointer_id, pi);
                return 0;
            }
            return 0;
        }

        case WM_POINTERUP:
        case WM_POINTERCAPTURECHANGED: {
            const UINT32 pointer_id = GET_POINTERID_WPARAM(wp);
            POINTER_INFO pi{};
            const bool have_info = GetPointerInfo(pointer_id, &pi) != FALSE;
            if (!have_info) {
                pi.dwTime = static_cast<DWORD>(GetTickCount64());
            }
            HandlePointerUpOrCancel(pointer_id, pi, msg == WM_POINTERCAPTURECHANGED);
            return 0;
        }

        case WM_CANCELMODE: {
            action_scratch_.clear();
            ClearActivePointers();
            gesture_engine_.Reset(action_scratch_);
            buttons_.ReleaseAll(action_scratch_);
            if (callbacks_.on_actions && !action_scratch_.empty()) {
                callbacks_.on_actions(action_scratch_);
            }
            Redraw(cached_cfg_, cached_pad_mode_, cached_collapsed_, cached_dialogue_open_);
            return 0;
        }

        default:
            return DefWindowProcW(hwnd_, msg, wp, lp);
    }
}

void HudWindow::HandlePointerDown(UINT32 pointer_id, const POINTER_INFO& pi) {
    const Vec2 dip = ScreenPixelToLocalDip(pi.ptPixelLocation);
    const uint64_t time_ms = PointerTimeMs(pi);
    action_scratch_.clear();

    if (const auto btn = layout_.HitTestButton(dip); btn.has_value()) {
        const uint64_t epoch = redraw_epoch_;
        buttons_.OnButtonDown(*btn, pointer_id, time_ms, action_scratch_);
        if (callbacks_.on_actions && !action_scratch_.empty()) {
            callbacks_.on_actions(action_scratch_);
        }
        if (redraw_epoch_ == epoch && hwnd_ != nullptr && IsWindowVisible(hwnd_)) {
            Redraw(cached_cfg_, cached_pad_mode_, cached_collapsed_, cached_dialogue_open_);
        }
        return;
    }

    if (layout_.HitTestDockHeader(dip) && dock_drag_pointer_id_ == 0) {
        dock_drag_pointer_id_ = pointer_id;
        dock_drag_offset_ = {dip.x - layout_.dock_pad_rect.left, dip.y - layout_.dock_pad_rect.top};
        return;
    }

    if (pi.pointerType == PT_TOUCH && layout_.HitTestDockBody(dip)) {
        buttons_.NotifyExternalActivity();
        pad_pointers_.insert(pointer_id);
        gesture_engine_.OnPointerDown(
            PointerSample{pointer_id, dip, time_ms}, buttons_.GetActiveModifiers(), action_scratch_);
        if (callbacks_.on_actions && !action_scratch_.empty()) {
            callbacks_.on_actions(action_scratch_);
        }
    }
}

void HudWindow::HandlePointerUpdate(UINT32 pointer_id, const POINTER_INFO& pi) {
    const Vec2 dip = ScreenPixelToLocalDip(pi.ptPixelLocation);

    if (pointer_id == dock_drag_pointer_id_) {
        const Vec2 top_left = dip - dock_drag_offset_;
        const Vec2 norm = NormalizeDockPosition(
            top_left, layout_.width_dip, layout_.height_dip, cached_cfg_);
        if (callbacks_.on_dock_moved) {
            callbacks_.on_dock_moved(norm, false);
        }
        return;
    }

    if (pad_pointers_.contains(pointer_id)) {
        action_scratch_.clear();
        gesture_engine_.OnPointerMove(
            PointerSample{pointer_id, dip, PointerTimeMs(pi)},
            buttons_.GetActiveModifiers(),
            action_scratch_);
        if (callbacks_.on_actions && !action_scratch_.empty()) {
            callbacks_.on_actions(action_scratch_);
        }
    }
}

void HudWindow::HandlePointerUpOrCancel(UINT32 pointer_id, const POINTER_INFO& pi, bool cancelled) {
    const Vec2 dip = ScreenPixelToLocalDip(pi.ptPixelLocation);
    const uint64_t time_ms = PointerTimeMs(pi);

    if (pointer_id == dock_drag_pointer_id_) {
        dock_drag_pointer_id_ = 0;
        const Vec2 top_left = dip - dock_drag_offset_;
        const Vec2 norm = NormalizeDockPosition(
            top_left, layout_.width_dip, layout_.height_dip, cached_cfg_);
        if (callbacks_.on_dock_moved) {
            callbacks_.on_dock_moved(norm, true);
        }
        return;
    }

    if (buttons_.ButtonForPointer(pointer_id).has_value()) {
        const uint64_t epoch = redraw_epoch_;
        action_scratch_.clear();
        if (cancelled) {
            buttons_.OnPointerCancel(pointer_id, action_scratch_);
        } else {
            buttons_.OnButtonUp(pointer_id, time_ms, action_scratch_);
        }
        if (callbacks_.on_actions && !action_scratch_.empty()) {
            callbacks_.on_actions(action_scratch_);
        }
        if (redraw_epoch_ == epoch && hwnd_ != nullptr && IsWindowVisible(hwnd_)) {
            Redraw(cached_cfg_, cached_pad_mode_, cached_collapsed_, cached_dialogue_open_);
        }
        return;
    }

    if (pad_pointers_.contains(pointer_id)) {
        pad_pointers_.erase(pointer_id);
        action_scratch_.clear();
        if (cancelled) {
            gesture_engine_.OnPointerCancel(pointer_id, action_scratch_);
        } else {
            gesture_engine_.OnPointerUp(
                PointerSample{pointer_id, dip, time_ms},
                buttons_.GetActiveModifiers(),
                action_scratch_);
        }
        if (callbacks_.on_actions && !action_scratch_.empty()) {
            callbacks_.on_actions(action_scratch_);
        }
    }
}

}  // namespace touchpath::win32
