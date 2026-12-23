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

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/layout.hpp"
#include "win32/com_ptr.hpp"

#include <d2d1.h>
#include <dwrite.h>

namespace touchpath::win32 {

class HudRenderer {
public:
    HudRenderer() = default;
    ~HudRenderer();

    HudRenderer(const HudRenderer&) = delete;
    HudRenderer& operator=(const HudRenderer&) = delete;

    bool Initialize();
    void Shutdown();

    // Renders the HUD layout at (screen_left, screen_top) with physical pixel size
    // (pixel_w, pixel_h) and presents it via UpdateLayeredWindow.
    bool RenderAndPresent(HWND hwnd, int screen_left, int screen_top, int pixel_w, int pixel_h,
                          float dpi, const HudLayout& layout, const ButtonStateManager& buttons,
                          const Config& cfg, bool dialogue_open);

private:
    bool EnsureDeviceResources();
    void DiscardDeviceResources();
    bool EnsureBackBuffer(int pixel_w, int pixel_h);
    void ReleaseBackBuffer();

    ComPtr<ID2D1Factory> d2d_factory_;
    ComPtr<IDWriteFactory> dwrite_factory_;
    ComPtr<IDWriteTextFormat> text_format_btn_;
    ComPtr<IDWriteTextFormat> text_format_small_;

    ComPtr<ID2D1DCRenderTarget> rt_;
    ComPtr<ID2D1SolidColorBrush> brush_;

    HDC mem_dc_ = nullptr;
    HBITMAP dib_ = nullptr;
    HGDIOBJ old_bmp_ = nullptr;
    int buf_w_ = 0;
    int buf_h_ = 0;
};

}  // namespace touchpath::win32
