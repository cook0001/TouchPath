#pragma once

#include "core/button_state.hpp"
#include "core/config.hpp"
#include "core/gesture_engine.hpp"
#include "win32/hud_window.hpp"
#include "win32/input_dispatcher.hpp"
#include "win32/trackpad_window.hpp"
#include "win32/tray_icon.hpp"
#include "win32/window_tracker.hpp"

#include <filesystem>
#include <vector>

namespace touchpath::win32 {

class App {
public:
    App() = default;
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int Run(HINSTANCE instance);

private:
    void LoadOrCreateConfig();
    void SaveConfig() const;
    void OpenConfigDirectory() const;

    void HandleActions(const std::vector<Action>& actions);
    void HandleTargetState(const TargetState& state);
    void SetPadMode(PadMode mode);
    void SetAttachMode(AttachMode mode);
    void ToggleLeftHanded();
    void ToggleCollapse();
    void ResetAllInputs();
    void SyncOverlayVisibilityAndLayout();

    std::filesystem::path config_path_;
    Config config_;
    PadMode pad_mode_ = PadMode::Docked;
    bool collapsed_ = false;
    bool dialogue_open_ = false;
    TargetState target_state_{};

    ButtonStateManager buttons_;
    GestureEngine gesture_engine_;
    InputDispatcher dispatcher_;
    WindowTracker tracker_;
    HudWindow hud_{buttons_, gesture_engine_};
    TrackpadWindow trackpad_{buttons_, gesture_engine_};
    TrayIcon tray_;
};

}  // namespace touchpath::win32
