#pragma once

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/gesture_engine.hpp"
#include "win32/com_ptr.hpp"

#include <functional>
#include <vector>

namespace touchpath::win32 {

struct TrackpadCallbacks {
    std::function<void(const std::vector<Action>&)> on_actions;
    std::function<void()> on_non_touch_detected;
};

// Invisible full-viewport WM_POINTER capture surface for Fullscreen Trackpad mode.
// Uses LWA_ALPHA (alpha = 1) + a 5x5 pixel cursor cutout region so SendInput mouse
// hover, clicks, drags, and scroll wheels pass straight through to RuneLite.
class TrackpadWindow {
public:
    TrackpadWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine);
    ~TrackpadWindow();

    TrackpadWindow(const TrackpadWindow&) = delete;
    TrackpadWindow& operator=(const TrackpadWindow&) = delete;

    bool Create(HINSTANCE instance, TrackpadCallbacks callbacks);
    void Destroy();

    void SetBounds(const RECT& target_bounds, float top_inset_dip, HWND insert_after_hwnd);
    void Show(HWND insert_after_hwnd);
    void Hide();
    bool IsVisible() const noexcept { return visible_; }

    // Moves the 5x5 pixel cutout to the current hardware cursor hotspot.
    void SyncCursorCutout();

    HWND Handle() const noexcept { return hwnd_; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);
    Vec2 ScreenPixelToLocalDip(POINT pt) const noexcept;

    ButtonStateManager& buttons_;
    GestureEngine& gesture_engine_;
    TrackpadCallbacks callbacks_;

    HWND hwnd_ = nullptr;
    RECT bounds_{};
    float dpi_ = 96.0f;
    bool visible_ = false;

    int last_cutout_x_ = -99999;
    int last_cutout_y_ = -99999;
    std::vector<Action> action_scratch_;
};

}  // namespace touchpath::win32
