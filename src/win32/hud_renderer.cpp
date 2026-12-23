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

#include "win32/hud_renderer.hpp"

#include <algorithm>
#include <string>

namespace touchpath::win32 {

namespace {

// Restrained dark slate surface with a single warm amber accent (#D99B26).
D2D1_COLOR_F Rgba(uint8_t r, uint8_t g, uint8_t b, float a) noexcept {
    return D2D1::ColorF(
        static_cast<float>(r) / 255.0f,
        static_cast<float>(g) / 255.0f,
        static_cast<float>(b) / 255.0f,
        std::clamp(a, 0.0f, 1.0f));
}

D2D1_RECT_F ToD2dRect(const Rect& r) noexcept {
    return D2D1::RectF(r.left, r.top, r.right, r.bottom);
}

}  // namespace

HudRenderer::~HudRenderer() {
    Shutdown();
}

void HudRenderer::Shutdown() {
    DiscardDeviceResources();
    ReleaseBackBuffer();
    text_format_small_.Reset();
    text_format_btn_.Reset();
    dwrite_factory_.Reset();
    d2d_factory_.Reset();
}

bool HudRenderer::Initialize() {
    HRESULT hr = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        __uuidof(ID2D1Factory),
        nullptr,
        reinterpret_cast<void**>(d2d_factory_.Put()));
    if (FAILED(hr)) return false;

    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(dwrite_factory_.Put()));
    if (FAILED(hr)) return false;

    hr = dwrite_factory_->CreateTextFormat(
        L"Segoe UI",
        nullptr,
        DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        11.5f,
        L"en-US",
        text_format_btn_.Put());
    if (FAILED(hr)) return false;

    text_format_btn_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    text_format_btn_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    text_format_btn_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

    hr = dwrite_factory_->CreateTextFormat(
        L"Segoe UI",
        nullptr,
        DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        9.5f,
        L"en-US",
        text_format_small_.Put());
    if (FAILED(hr)) return false;

    text_format_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    text_format_small_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    text_format_small_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

    return EnsureDeviceResources();
}

bool HudRenderer::EnsureDeviceResources() {
    if (rt_ && brush_) return true;
    if (!d2d_factory_) return false;

    const D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f,
        96.0f,
        D2D1_RENDER_TARGET_USAGE_NONE,
        D2D1_FEATURE_LEVEL_DEFAULT);

    HRESULT hr = d2d_factory_->CreateDCRenderTarget(&props, rt_.Put());
    if (FAILED(hr)) return false;

    // Grayscale antialiasing prevents ClearType color fringing on premultiplied layered alpha.
    rt_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

    hr = rt_->CreateSolidColorBrush(Rgba(255, 255, 255, 1.0f), brush_.Put());
    if (FAILED(hr)) {
        rt_.Reset();
        return false;
    }
    return true;
}

void HudRenderer::DiscardDeviceResources() {
    brush_.Reset();
    rt_.Reset();
}

bool HudRenderer::EnsureBackBuffer(int pixel_w, int pixel_h) {
    if (pixel_w <= 0 || pixel_h <= 0) return false;
    if (mem_dc_ != nullptr && dib_ != nullptr && buf_w_ == pixel_w && buf_h_ == pixel_h) {
        return true;
    }

    ReleaseBackBuffer();

    HDC screen_dc = GetDC(nullptr);
    mem_dc_ = CreateCompatibleDC(screen_dc);
    ReleaseDC(nullptr, screen_dc);
    if (!mem_dc_) return false;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = pixel_w;
    bmi.bmiHeader.biHeight = -pixel_h;  // Top-down DIB required for Direct2D
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    dib_ = CreateDIBSection(mem_dc_, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib_) {
        ReleaseBackBuffer();
        return false;
    }

    old_bmp_ = SelectObject(mem_dc_, dib_);
    buf_w_ = pixel_w;
    buf_h_ = pixel_h;
    return true;
}

void HudRenderer::ReleaseBackBuffer() {
    if (mem_dc_ != nullptr && old_bmp_ != nullptr) {
        SelectObject(mem_dc_, old_bmp_);
        old_bmp_ = nullptr;
    }
    if (dib_ != nullptr) {
        DeleteObject(dib_);
        dib_ = nullptr;
    }
    if (mem_dc_ != nullptr) {
        DeleteDC(mem_dc_);
        mem_dc_ = nullptr;
    }
    buf_w_ = 0;
    buf_h_ = 0;
}

bool HudRenderer::RenderAndPresent(HWND hwnd, int screen_left, int screen_top, int pixel_w,
                                   int pixel_h, float dpi, const HudLayout& layout,
                                   const ButtonStateManager& buttons, const Config& cfg,
                                   bool dialogue_open) {
    if (!EnsureBackBuffer(pixel_w, pixel_h)) return false;

    for (int attempt = 0; attempt < 2; ++attempt) {
        if (!EnsureDeviceResources()) return false;

        const RECT bind_rect{0, 0, pixel_w, pixel_h};
        HRESULT hr = rt_->BindDC(mem_dc_, &bind_rect);
        if (FAILED(hr)) {
            DiscardDeviceResources();
            continue;
        }

        rt_->SetDpi(dpi, dpi);
        rt_->BeginDraw();
        rt_->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

        const float base_alpha = std::clamp(cfg.rail_opacity, 0.35f, 1.0f);

        // Draw docked trackpad surface first
        if (!layout.dock_pad_rect.Empty()) {
            const D2D1_ROUNDED_RECT pad_rr =
                D2D1::RoundedRect(ToD2dRect(layout.dock_pad_rect), 8.0f, 8.0f);
            brush_->SetColor(Rgba(18, 20, 24, base_alpha * 0.72f));
            rt_->FillRoundedRectangle(pad_rr, brush_.Get());

            // Header drag strip
            const D2D1_ROUNDED_RECT hdr_rr =
                D2D1::RoundedRect(ToD2dRect(layout.dock_pad_header_rect), 6.0f, 6.0f);
            brush_->SetColor(Rgba(28, 32, 39, std::min(1.0f, base_alpha * 0.94f)));
            rt_->FillRoundedRectangle(hdr_rr, brush_.Get());

            // Subtle divider line below header
            brush_->SetColor(Rgba(52, 59, 71, 0.85f));
            rt_->DrawLine(
                D2D1::Point2F(layout.dock_pad_rect.left + 1.0f, layout.dock_pad_header_rect.bottom),
                D2D1::Point2F(layout.dock_pad_rect.right - 1.0f, layout.dock_pad_header_rect.bottom),
                brush_.Get(),
                1.0f);

            // Header label
            brush_->SetColor(Rgba(160, 170, 184, 0.92f));
            const std::wstring header_text = L"TRACKPAD";
            rt_->DrawTextW(
                header_text.c_str(),
                static_cast<UINT32>(header_text.size()),
                text_format_small_.Get(),
                ToD2dRect(layout.dock_pad_header_rect),
                brush_.Get());

            // Subtle center reference mark inside trackpad body
            const Vec2 body_center{
                layout.dock_pad_rect.Center().x,
                (layout.dock_pad_header_rect.bottom + layout.dock_pad_rect.bottom) * 0.5f};
            brush_->SetColor(Rgba(92, 102, 118, 0.35f));
            rt_->DrawLine(
                D2D1::Point2F(body_center.x - 8.0f, body_center.y),
                D2D1::Point2F(body_center.x + 8.0f, body_center.y),
                brush_.Get(),
                1.0f);
            rt_->DrawLine(
                D2D1::Point2F(body_center.x, body_center.y - 8.0f),
                D2D1::Point2F(body_center.x, body_center.y + 8.0f),
                brush_.Get(),
                1.0f);

            // Outer border
            brush_->SetColor(Rgba(62, 70, 84, 0.90f));
            rt_->DrawRoundedRectangle(pad_rr, brush_.Get(), 1.0f);
        }

        // Draw HUD buttons
        for (const HudButton& btn : layout.buttons) {
            const ButtonVisualState vs = buttons.VisualState(btn.id);
            const bool special_active =
                (btn.id == ButtonId::DialogueToggle && dialogue_open) ||
                (btn.id == ButtonId::PadMode && btn.accent_when_active);
            const bool is_accented = vs.latched || special_active;

            const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(ToD2dRect(btn.rect), 6.0f, 6.0f);

            if (vs.pressed) {
                brush_->SetColor(is_accented ? Rgba(217, 155, 38, 0.38f) : Rgba(46, 53, 64, 0.96f));
            } else if (is_accented) {
                brush_->SetColor(Rgba(217, 155, 38, 0.22f));
            } else {
                brush_->SetColor(Rgba(20, 22, 26, base_alpha));
            }
            rt_->FillRoundedRectangle(rr, brush_.Get());

            if (is_accented || vs.pressed) {
                brush_->SetColor(is_accented ? Rgba(217, 155, 38, 0.98f) : Rgba(130, 142, 160, 0.95f));
                rt_->DrawRoundedRectangle(rr, brush_.Get(), is_accented ? 1.5f : 1.0f);
            } else {
                brush_->SetColor(Rgba(58, 66, 78, 0.90f));
                rt_->DrawRoundedRectangle(rr, brush_.Get(), 1.0f);
            }

            brush_->SetColor(is_accented ? Rgba(245, 206, 118, 1.0f) : Rgba(232, 236, 242, 0.96f));
            const std::wstring wlabel = Utf8ToWide(btn.label);
            rt_->DrawTextW(
                wlabel.c_str(),
                static_cast<UINT32>(wlabel.size()),
                text_format_btn_.Get(),
                ToD2dRect(btn.rect),
                brush_.Get());
        }

        hr = rt_->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET) {
            DiscardDeviceResources();
            continue;
        }
        if (FAILED(hr)) return false;

        POINT dst_pt{screen_left, screen_top};
        SIZE win_size{pixel_w, pixel_h};
        POINT src_pt{0, 0};
        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;

        return UpdateLayeredWindow(
                   hwnd, nullptr, &dst_pt, &win_size, mem_dc_, &src_pt, 0, &blend, ULW_ALPHA) != FALSE;
    }

    return false;
}

}  // namespace touchpath::win32
