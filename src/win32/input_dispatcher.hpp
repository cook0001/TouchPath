#pragma once

#include "core/types.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <unordered_set>

namespace touchpath::win32 {

class InputDispatcher {
public:
    InputDispatcher() = default;
    ~InputDispatcher();

    InputDispatcher(const InputDispatcher&) = delete;
    InputDispatcher& operator=(const InputDispatcher&) = delete;

    void SetMouseHooks(std::function<void()> before_mouse, std::function<void()> after_mouse_move);

    void Dispatch(const Action& action);
    void ReleaseAll();
    void ToggleTouchKeyboard();

private:
    void SendMouseMoveRelative(int32_t dx, int32_t dy);
    void SendMouseButton(MouseButton button, bool down);
    void SendMouseClick(MouseButton button);
    void SendMouseWheel(int32_t delta);
    void SendKey(uint16_t vk_code, bool down);

    std::unordered_set<uint16_t> held_keys_;
    std::array<bool, 3> held_buttons_{false, false, false};

    std::function<void()> before_mouse_;
    std::function<void()> after_mouse_move_;
};

}  // namespace touchpath::win32
