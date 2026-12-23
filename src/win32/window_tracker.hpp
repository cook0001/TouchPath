#pragma once

#include "core/config.hpp"
#include "win32/com_ptr.hpp"

#include <functional>

namespace touchpath::win32 {

struct TargetState {
    bool visible = false;
    HWND target_hwnd = nullptr;
    RECT bounds{};  // Physical screen pixels
};

class WindowTracker {
public:
    using StateCallback = std::function<void(const TargetState&)>;

    WindowTracker() = default;
    ~WindowTracker();

    WindowTracker(const WindowTracker&) = delete;
    WindowTracker& operator=(const WindowTracker&) = delete;

    bool Start(const Config& cfg, StateCallback callback);
    void Stop();
    void UpdateConfig(const Config& cfg);
    void RefreshNow();

    const TargetState& CurrentState() const noexcept { return state_; }

private:
    static void CALLBACK WinEventProc(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG id_object,
                                      LONG id_child, DWORD event_thread, DWORD event_time);

    void HandleEvent(DWORD event, HWND hwnd);
    bool MatchesTarget(HWND hwnd) const;
    TargetState ComputeState() const;
    void PublishIfChanged(const TargetState& next);

    static WindowTracker* s_instance_;

    Config config_;
    StateCallback callback_;
    TargetState state_{};

    HWINEVENTHOOK hook_foreground_ = nullptr;
    HWINEVENTHOOK hook_location_ = nullptr;
    HWINEVENTHOOK hook_minimize_ = nullptr;
    HWINEVENTHOOK hook_destroy_ = nullptr;
};

}  // namespace touchpath::win32
