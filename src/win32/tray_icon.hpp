#pragma once

#include "core/config.hpp"
#include "win32/com_ptr.hpp"

#include <functional>

namespace touchpath::win32 {

struct TrayCallbacks {
    std::function<void(PadMode)> on_set_pad_mode;
    std::function<void(AttachMode)> on_set_attach_mode;
    std::function<void()> on_toggle_left_handed;
    std::function<void()> on_toggle_collapse;
    std::function<void()> on_reload_config;
    std::function<void()> on_open_config_dir;
    std::function<void()> on_display_change;
    std::function<void()> on_exit;

    std::function<PadMode()> get_pad_mode;
    std::function<AttachMode()> get_attach_mode;
    std::function<bool()> get_left_handed;
    std::function<bool()> get_collapsed;
};

class TrayIcon {
public:
    TrayIcon() = default;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    bool Create(HINSTANCE instance, TrayCallbacks callbacks);
    void Destroy();

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);

    HICON CreateProgrammaticIcon();
    void ShowContextMenu();
    void HandleCommand(UINT cmd_id);
    void ReAddNotifyIcon();

    TrayCallbacks callbacks_;
    HWND hwnd_ = nullptr;
    HICON icon_ = nullptr;
    UINT taskbar_created_msg_ = 0;
    bool icon_added_ = false;
};

}  // namespace touchpath::win32
