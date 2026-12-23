#pragma once

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/gesture_engine.hpp"
#include "core/layout.hpp"
#include "win32/com_ptr.hpp"
#include "win32/hud_renderer.hpp"

#include <functional>
#include <unordered_set>
#include <vector>

namespace touchpath::win32 {

struct HudCallbacks {
    std::function<void(const std::vector<Action>&)> on_actions;
    std::function<void(Vec2 norm_pos, bool finished)> on_dock_moved;
};

class HudWindow {
public:
    HudWindow(ButtonStateManager& buttons, GestureEngine& gesture_engine);
    ~HudWindow();

    HudWindow(const HudWindow&) = delete;
    HudWindow& operator=(const HudWindow&) = delete;

    bool Create(HINSTANCE instance, HudCallbacks callbacks);
    void Destroy();

    void SetBoundsAndRedraw(const RECT& bounds, const Config& cfg, PadMode pad_mode, bool collapsed,
                            bool dialogue_open);
    void Redraw(const Config& cfg, PadMode pad_mode, bool collapsed, bool dialogue_open);
    void Show();
    void Hide();
    void ClearActivePointers();

    HWND Handle() const noexcept { return hwnd_; }
    float Dpi() const noexcept { return dpi_; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);

    void HandlePointerDown(UINT32 pointer_id, const POINTER_INFO& pi);
    void HandlePointerUpdate(UINT32 pointer_id, const POINTER_INFO& pi);
    void HandlePointerUpOrCancel(UINT32 pointer_id, const POINTER_INFO& pi, bool cancelled);
    Vec2 ScreenPixelToLocalDip(POINT pt) const noexcept;

    ButtonStateManager& buttons_;
    GestureEngine& gesture_engine_;
    HudRenderer renderer_;
    HudCallbacks callbacks_;

    HWND hwnd_ = nullptr;
    RECT bounds_{};
    float dpi_ = 96.0f;

    Config cached_cfg_;
    PadMode cached_pad_mode_ = PadMode::Docked;
    bool cached_collapsed_ = false;
    bool cached_dialogue_open_ = false;
    HudLayout layout_;

    uint32_t dock_drag_pointer_id_ = 0;
    Vec2 dock_drag_offset_{};
    uint64_t redraw_epoch_ = 0;
    std::unordered_set<uint32_t> pad_pointers_;
    std::vector<Action> action_scratch_;
};

}  // namespace touchpath::win32
