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

#include "win32/app.hpp"

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>

#include <fstream>
#include <sstream>

namespace touchpath::win32 {

namespace {

std::filesystem::path ResolveConfigPath() {
    wchar_t exe_path[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH) > 0) {
        std::filesystem::path dir = std::filesystem::path(exe_path).parent_path();
        std::filesystem::path local_cfg = dir / L"config.ini";
        if (std::filesystem::exists(local_cfg)) {
            return local_cfg;
        }
        // Prefer portable config next to exe if the directory is writable.
        std::error_code ec;
        std::filesystem::path probe = dir / L".touchpath_write_probe";
        {
            std::ofstream ofs(probe);
            if (ofs.good()) {
                ofs.close();
                std::filesystem::remove(probe, ec);
                return local_cfg;
            }
        }
        std::filesystem::remove(probe, ec);
    }

    PWSTR appdata = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appdata)) && appdata) {
        std::filesystem::path dir = std::filesystem::path(appdata) / L"TouchPath";
        CoTaskMemFree(appdata);
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir / L"config.ini";
    }

    return std::filesystem::path(L"config.ini");
}

}  // namespace

App::~App() {
    ResetAllInputs();
    tracker_.Stop();
    tray_.Destroy();
    trackpad_.Destroy();
    hud_.Destroy();
}

int App::Run(HINSTANCE instance) {
    // Per-Monitor V2 DPI awareness so DIP <-> physical pixel coordinates stay exact.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    const HRESULT com_hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool com_init = SUCCEEDED(com_hr);

    config_path_ = ResolveConfigPath();
    LoadOrCreateConfig();

    dispatcher_.SetMouseHooks(
        [this]() { trackpad_.SyncCursorCutout(); },
        [this]() { trackpad_.SyncCursorCutout(); });

    HudCallbacks hud_cb{};
    hud_cb.on_actions = [this](const std::vector<Action>& actions) { HandleActions(actions); };
    hud_cb.on_dock_moved = [this](Vec2 norm_pos, bool finished) {
        config_.dock_pad_x_norm = norm_pos.x;
        config_.dock_pad_y_norm = norm_pos.y;
        hud_.Redraw(config_, pad_mode_, collapsed_, dialogue_open_);
        if (finished) {
            SaveConfig();
        }
    };

    if (!hud_.Create(instance, std::move(hud_cb))) {
        if (com_init) CoUninitialize();
        return 1;
    }

    TrackpadCallbacks pad_cb{};
    pad_cb.on_actions = [this](const std::vector<Action>& actions) { HandleActions(actions); };
    pad_cb.on_non_touch_detected = [this]() {
        if (pad_mode_ == PadMode::Fullscreen) {
            SetPadMode(PadMode::Docked);
        }
    };

    if (!trackpad_.Create(instance, std::move(pad_cb))) {
        if (com_init) CoUninitialize();
        return 1;
    }

    TrayCallbacks tray_cb{};
    tray_cb.on_set_pad_mode = [this](PadMode mode) { SetPadMode(mode); };
    tray_cb.on_set_attach_mode = [this](AttachMode mode) { SetAttachMode(mode); };
    tray_cb.on_toggle_left_handed = [this]() { ToggleLeftHanded(); };
    tray_cb.on_toggle_collapse = [this]() { ToggleCollapse(); };
    tray_cb.on_reload_config = [this]() {
        ResetAllInputs();
        LoadOrCreateConfig();
        tracker_.UpdateConfig(config_);
        SyncOverlayVisibilityAndLayout();
    };
    tray_cb.on_open_config_dir = [this]() { OpenConfigDirectory(); };
    tray_cb.on_display_change = [this]() { tracker_.RefreshNow(); };
    tray_cb.on_exit = [this]() {
        ResetAllInputs();
        PostQuitMessage(0);
    };
    tray_cb.get_pad_mode = [this]() { return pad_mode_; };
    tray_cb.get_attach_mode = [this]() { return config_.attach_mode; };
    tray_cb.get_left_handed = [this]() { return config_.left_handed; };
    tray_cb.get_collapsed = [this]() { return collapsed_; };

    if (!tray_.Create(instance, std::move(tray_cb))) {
        if (com_init) CoUninitialize();
        return 1;
    }

    tracker_.Start(config_, [this](const TargetState& state) { HandleTargetState(state); });

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    ResetAllInputs();
    tracker_.Stop();
    tray_.Destroy();
    trackpad_.Destroy();
    hud_.Destroy();

    if (com_init) CoUninitialize();
    return static_cast<int>(msg.wParam);
}

void App::LoadOrCreateConfig() {
    std::ifstream ifs(config_path_, std::ios::binary);
    if (ifs.good()) {
        std::ostringstream oss;
        oss << ifs.rdbuf();
        config_ = ParseIni(oss.str());
    } else {
        config_ = Config{};
        SaveConfig();
    }

    pad_mode_ = config_.initial_pad_mode;
    buttons_.UpdateConfig(config_);
    gesture_engine_.UpdateConfig(config_);
}

void App::SaveConfig() const {
    std::error_code ec;
    if (config_path_.has_parent_path()) {
        std::filesystem::create_directories(config_path_.parent_path(), ec);
    }
    std::ofstream ofs(config_path_, std::ios::binary | std::ios::trunc);
    if (ofs.good()) {
        const std::string text = SerializeIni(config_);
        ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
    }
}

void App::OpenConfigDirectory() const {
    const std::filesystem::path dir =
        config_path_.has_parent_path() ? config_path_.parent_path() : std::filesystem::current_path();
    ShellExecuteW(nullptr, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void App::HandleActions(const std::vector<Action>& actions) {
    for (const Action& action : actions) {
        if (std::holds_alternative<CyclePadModeAction>(action)) {
            SetPadMode(NextPadMode(pad_mode_));
        } else if (std::holds_alternative<ToggleCollapseAction>(action)) {
            ToggleCollapse();
        } else if (std::holds_alternative<ToggleDialogueStripAction>(action)) {
            dialogue_open_ = !dialogue_open_;
            hud_.Redraw(config_, pad_mode_, collapsed_, dialogue_open_);
        } else {
            dispatcher_.Dispatch(action);
        }
    }
}

void App::HandleTargetState(const TargetState& state) {
    const bool lost_visibility = target_state_.visible && !state.visible;
    const bool target_changed =
        (target_state_.target_hwnd != state.target_hwnd) && (config_.attach_mode == AttachMode::AutoTarget);

    if (lost_visibility || target_changed) {
        ResetAllInputs();
    }

    target_state_ = state;
    SyncOverlayVisibilityAndLayout();
}

void App::SetPadMode(PadMode mode) {
    if (pad_mode_ == mode) return;
    ResetAllInputs();
    pad_mode_ = mode;
    config_.initial_pad_mode = mode;
    SaveConfig();
    SyncOverlayVisibilityAndLayout();
}

void App::SetAttachMode(AttachMode mode) {
    if (config_.attach_mode == mode) return;
    ResetAllInputs();
    config_.attach_mode = mode;
    SaveConfig();
    tracker_.UpdateConfig(config_);
}

void App::ToggleLeftHanded() {
    config_.left_handed = !config_.left_handed;
    config_.dock_pad_x_norm = -1.0f;
    config_.dock_pad_y_norm = -1.0f;
    SaveConfig();
    SyncOverlayVisibilityAndLayout();
}

void App::ToggleCollapse() {
    ResetAllInputs();
    collapsed_ = !collapsed_;
    if (collapsed_) {
        dialogue_open_ = false;
    }
    SyncOverlayVisibilityAndLayout();
}

void App::ResetAllInputs() {
    std::vector<Action> cleanup;
    gesture_engine_.Reset(cleanup);
    buttons_.ReleaseAll(cleanup);
    hud_.ClearActivePointers();
    for (const Action& a : cleanup) {
        dispatcher_.Dispatch(a);
    }
    dispatcher_.ReleaseAll();
}

void App::SyncOverlayVisibilityAndLayout() {
    if (!target_state_.visible) {
        trackpad_.Hide();
        hud_.Hide();
        return;
    }

    hud_.SetBoundsAndRedraw(
        target_state_.bounds, config_, pad_mode_, collapsed_, dialogue_open_);
    hud_.Show();

    const bool show_full_pad = (pad_mode_ == PadMode::Fullscreen && !collapsed_);
    if (show_full_pad) {
        trackpad_.SetBounds(
            target_state_.bounds, config_.fullscreen_top_inset_dip, hud_.Handle());
        trackpad_.Show(hud_.Handle());
    } else {
        trackpad_.Hide();
    }
}

}  // namespace touchpath::win32
