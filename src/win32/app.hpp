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
