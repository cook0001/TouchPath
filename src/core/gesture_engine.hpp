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

#include "core/config.hpp"
#include "core/types.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace touchpath {

struct ActiveModifiers {
    bool rmb_active = false;
    bool mmb_active = false;
    bool lmb_drag_active = false;
};

class GestureEngine {
public:
    enum class State : uint8_t {
        Idle,
        OneFingerPending,
        OneFingerMove,
        TwoFingerPending,
        TwoFingerCameraDrag,
        TwoFingerPinch,
        ThreeFingerScroll,
        Cooldown,
    };

    explicit GestureEngine(const Config& config = {});

    void UpdateConfig(const Config& config);

    void OnPointerDown(const PointerSample& sample, ActiveModifiers mods, std::vector<Action>& out);
    void OnPointerMove(const PointerSample& sample, ActiveModifiers mods, std::vector<Action>& out);
    void OnPointerUp(const PointerSample& sample, ActiveModifiers mods, std::vector<Action>& out);
    void OnPointerCancel(uint32_t pointer_id, std::vector<Action>& out);
    void Reset(std::vector<Action>& out);

    State CurrentState() const noexcept { return state_; }
    size_t ActiveContactCount() const noexcept { return contact_count_; }
    std::optional<MouseButton> HeldButton() const noexcept { return held_button_; }

private:
    struct Contact {
        uint32_t id = 0;
        Vec2 start_pos{};
        Vec2 prev_pos{};
        Vec2 cur_pos{};
        uint64_t down_time_ms = 0;
        uint64_t last_time_ms = 0;
        float max_travel_dip = 0.0f;
    };

    static constexpr size_t kMaxContacts = 10;

    Contact* FindContact(uint32_t id) noexcept;
    void RemoveContact(uint32_t id) noexcept;
    Vec2 ComputeCentroid() const noexcept;
    float ComputePairDistance() const noexcept;
    void ReleaseHeldButton(std::vector<Action>& out);
    void EmitRelativeDelta(Vec2 delta_dip, uint64_t dt_ms, bool is_camera, std::vector<Action>& out);
    void EnterTwoFingerPending(uint64_t now_ms, std::vector<Action>& out);
    void EnterThreeFingerScroll(std::vector<Action>& out);

    Config config_;
    std::array<Contact, kMaxContacts> contacts_{};
    size_t contact_count_ = 0;

    State state_ = State::Idle;
    std::optional<MouseButton> held_button_;

    // Sub-pixel residual accumulators for relative movement, pinch, and scroll
    float residual_x_ = 0.0f;
    float residual_y_ = 0.0f;
    float pinch_accum_ = 0.0f;
    float scroll_accum_ = 0.0f;

    // Multi-finger baseline tracking
    Vec2 group_start_centroid_{};
    Vec2 group_prev_centroid_{};
    float pair_start_dist_ = 0.0f;
    float pair_prev_dist_ = 0.0f;
    uint64_t group_start_time_ms_ = 0;
    uint64_t group_last_time_ms_ = 0;
};

}  // namespace touchpath
