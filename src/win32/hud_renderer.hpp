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
