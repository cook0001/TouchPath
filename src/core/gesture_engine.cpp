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

#include "core/gesture_engine.hpp"

#include <algorithm>
#include <cmath>

namespace touchpath {

namespace {

float Length(Vec2 v) noexcept {
    return std::hypot(v.x, v.y);
}

}  // namespace

GestureEngine::GestureEngine(const Config& config) : config_(config) {}

void GestureEngine::UpdateConfig(const Config& config) {
    config_ = config;
}

GestureEngine::Contact* GestureEngine::FindContact(uint32_t id) noexcept {
    for (size_t i = 0; i < contact_count_; ++i) {
        if (contacts_[i].id == id) return &contacts_[i];
    }
    return nullptr;
}

void GestureEngine::RemoveContact(uint32_t id) noexcept {
    for (size_t i = 0; i < contact_count_; ++i) {
        if (contacts_[i].id == id) {
            for (size_t j = i + 1; j < contact_count_; ++j) {
                contacts_[j - 1] = contacts_[j];
            }
            --contact_count_;
            return;
        }
    }
}

Vec2 GestureEngine::ComputeCentroid() const noexcept {
    if (contact_count_ == 0) return {};
    Vec2 sum{};
    for (size_t i = 0; i < contact_count_; ++i) {
        sum.x += contacts_[i].cur_pos.x;
        sum.y += contacts_[i].cur_pos.y;
    }
    const float inv = 1.0f / static_cast<float>(contact_count_);
    return {sum.x * inv, sum.y * inv};
}

float GestureEngine::ComputePairDistance() const noexcept {
    if (contact_count_ < 2) return 0.0f;
    return Length(contacts_[1].cur_pos - contacts_[0].cur_pos);
}

void GestureEngine::ReleaseHeldButton(std::vector<Action>& out) {
    if (held_button_.has_value()) {
        out.push_back(MouseUpAction{*held_button_});
        held_button_.reset();
    }
}

void GestureEngine::EmitRelativeDelta(Vec2 delta_dip, uint64_t dt_ms, bool is_camera,
                                      std::vector<Action>& out) {
    const float dist = Length(delta_dip);
    if (dist <= 0.0f) return;

    float gain = is_camera ? config_.camera_sensitivity : config_.pointer_sensitivity;
    if (!is_camera && config_.pointer_acceleration > 0.0f) {
        const float dt = std::clamp(static_cast<float>(dt_ms), 4.0f, 50.0f);
        const float speed_dip_per_ms = dist / dt;
        const float boost = 1.0f + config_.pointer_acceleration * std::min(speed_dip_per_ms, 2.5f);
        gain *= boost;
    }

    residual_x_ += delta_dip.x * gain;
    residual_y_ += delta_dip.y * gain;

    const int32_t ix = static_cast<int32_t>(std::trunc(residual_x_));
    const int32_t iy = static_cast<int32_t>(std::trunc(residual_y_));
    if (ix != 0 || iy != 0) {
        residual_x_ -= static_cast<float>(ix);
        residual_y_ -= static_cast<float>(iy);
        out.push_back(MoveRelativeAction{ix, iy});
    }
}

void GestureEngine::EnterTwoFingerPending(uint64_t now_ms, std::vector<Action>& out) {
    ReleaseHeldButton(out);
    residual_x_ = 0.0f;
    residual_y_ = 0.0f;
    pinch_accum_ = 0.0f;
    for (size_t i = 0; i < contact_count_; ++i) {
        contacts_[i].start_pos = contacts_[i].cur_pos;
        contacts_[i].max_travel_dip = 0.0f;
    }
    group_start_centroid_ = ComputeCentroid();
    group_prev_centroid_ = group_start_centroid_;
    pair_start_dist_ = ComputePairDistance();
    pair_prev_dist_ = pair_start_dist_;
    group_start_time_ms_ = now_ms;
    group_last_time_ms_ = now_ms;
    state_ = State::TwoFingerPending;
}

void GestureEngine::EnterThreeFingerScroll(std::vector<Action>& out) {
    ReleaseHeldButton(out);
    residual_x_ = 0.0f;
    residual_y_ = 0.0f;
    scroll_accum_ = 0.0f;
    group_start_centroid_ = ComputeCentroid();
    group_prev_centroid_ = group_start_centroid_;
    state_ = State::ThreeFingerScroll;
}

void GestureEngine::OnPointerDown(const PointerSample& sample, ActiveModifiers /*mods*/,
                                  std::vector<Action>& out) {
    Contact* existing = FindContact(sample.id);
    if (existing != nullptr) {
        existing->prev_pos = existing->cur_pos;
        existing->cur_pos = sample.pos;
        existing->last_time_ms = sample.time_ms;
        return;
    }

    if (contact_count_ >= kMaxContacts) return;

    contacts_[contact_count_++] = Contact{
        .id = sample.id,
        .start_pos = sample.pos,
        .prev_pos = sample.pos,
        .cur_pos = sample.pos,
        .down_time_ms = sample.time_ms,
        .last_time_ms = sample.time_ms,
        .max_travel_dip = 0.0f,
    };

    if (contact_count_ == 1) {
        residual_x_ = 0.0f;
        residual_y_ = 0.0f;
        pinch_accum_ = 0.0f;
        scroll_accum_ = 0.0f;
        state_ = State::OneFingerPending;
        return;
    }

    if (state_ == State::Cooldown) return;

    if (contact_count_ == 2) {
        EnterTwoFingerPending(sample.time_ms, out);
    } else if (contact_count_ >= 3 && state_ != State::ThreeFingerScroll) {
        EnterThreeFingerScroll(out);
    }
}

void GestureEngine::OnPointerMove(const PointerSample& sample, ActiveModifiers mods,
                                  std::vector<Action>& out) {
    Contact* c = FindContact(sample.id);
    if (c == nullptr) return;

    const uint64_t dt_ms =
        (sample.time_ms > c->last_time_ms) ? (sample.time_ms - c->last_time_ms) : 8;
    const Vec2 step = sample.pos - c->cur_pos;
    c->prev_pos = c->cur_pos;
    c->cur_pos = sample.pos;
    c->last_time_ms = sample.time_ms;
    c->max_travel_dip = std::max(c->max_travel_dip, Length(c->cur_pos - c->start_pos));

    switch (state_) {
        case State::Idle:
        case State::Cooldown:
            return;

        case State::OneFingerPending: {
            if (c->max_travel_dip >= config_.tap_max_move_dip) {
                state_ = State::OneFingerMove;
                if (mods.mmb_active) {
                    held_button_ = MouseButton::Middle;
                    out.push_back(MouseDownAction{MouseButton::Middle});
                } else if (mods.lmb_drag_active) {
                    held_button_ = MouseButton::Left;
                    out.push_back(MouseDownAction{MouseButton::Left});
                }
                const bool is_camera = held_button_ == MouseButton::Middle;
                EmitRelativeDelta(c->cur_pos - c->start_pos, dt_ms, is_camera, out);
            }
            return;
        }

        case State::OneFingerMove: {
            const bool is_camera = held_button_ == MouseButton::Middle;
            EmitRelativeDelta(step, dt_ms, is_camera, out);
            return;
        }

        case State::TwoFingerPending: {
            if (contact_count_ < 2) return;
            const Vec2 centroid = ComputeCentroid();
            const float dist = ComputePairDistance();
            const float centroid_travel = Length(centroid - group_start_centroid_);
            const float dist_delta = std::abs(dist - pair_start_dist_);

            // Evaluate per-finger displacements so sequential single-pointer WM_POINTERUPDATE
            // packets during a parallel 2-finger drag are never misread as a pinch.
            const Vec2 d0 = contacts_[0].cur_pos - contacts_[0].start_pos;
            const Vec2 d1 = contacts_[1].cur_pos - contacts_[1].start_pos;
            const float len0 = Length(d0);
            const float len1 = Length(d1);
            const float dot = d0.x * d1.x + d0.y * d1.y;
            const bool both_moved = (len0 >= 6.0f && len1 >= 6.0f);

            const float pinch_threshold = std::max(config_.tap_max_move_dip * 1.25f, 15.0f);
            const float drag_threshold = std::max(config_.tap_max_move_dip, 12.0f);
            const uint64_t elapsed = (sample.time_ms >= group_start_time_ms_)
                                         ? (sample.time_ms - group_start_time_ms_)
                                         : 0;

            const bool symmetric_pinch =
                both_moved && (dot <= 0.15f * len0 * len1) &&
                (dist_delta >= pinch_threshold) && (dist_delta > centroid_travel * 1.15f);
            const bool anchored_pinch =
                !both_moved && (elapsed >= 35) && (std::min(len0, len1) < 4.0f) &&
                (dist_delta >= std::max(pinch_threshold * 1.8f, 28.0f));

            const bool parallel_drag =
                both_moved && (dot > 0.25f * len0 * len1) && (centroid_travel >= drag_threshold);
            const bool fallback_drag =
                (elapsed >= 35) && (centroid_travel >= drag_threshold * 1.6f) &&
                (dist_delta < pinch_threshold);

            if (symmetric_pinch || anchored_pinch) {
                state_ = State::TwoFingerPinch;
                pinch_accum_ = dist - pair_start_dist_;
                pair_prev_dist_ = dist;
                group_prev_centroid_ = centroid;
                group_last_time_ms_ = sample.time_ms;
                const float notch = config_.pinch_pixels_per_notch;
                while (std::abs(pinch_accum_) >= notch) {
                    const int32_t dir = (pinch_accum_ > 0.0f) ? 1 : -1;
                    pinch_accum_ -= static_cast<float>(dir) * notch;
                    const int32_t signed_delta =
                        (config_.invert_pinch_zoom ? -dir : dir) * kWheelDelta;
                    out.push_back(MouseWheelAction{signed_delta});
                }
            } else if (parallel_drag || fallback_drag) {
                state_ = State::TwoFingerCameraDrag;
                held_button_ = MouseButton::Middle;
                out.push_back(MouseDownAction{MouseButton::Middle});
                const uint64_t gdt =
                    (sample.time_ms > group_last_time_ms_) ? (sample.time_ms - group_last_time_ms_) : 8;
                EmitRelativeDelta(centroid - group_start_centroid_, gdt, true, out);
                group_prev_centroid_ = centroid;
                pair_prev_dist_ = dist;
                group_last_time_ms_ = sample.time_ms;
            }
            return;
        }

        case State::TwoFingerCameraDrag: {
            if (contact_count_ < 2) return;
            const Vec2 centroid = ComputeCentroid();
            const uint64_t gdt =
                (sample.time_ms > group_last_time_ms_) ? (sample.time_ms - group_last_time_ms_) : 8;
            EmitRelativeDelta(centroid - group_prev_centroid_, gdt, true, out);
            group_prev_centroid_ = centroid;
            group_last_time_ms_ = sample.time_ms;
            return;
        }

        case State::TwoFingerPinch: {
            if (contact_count_ < 2) return;
            const float dist = ComputePairDistance();
            pinch_accum_ += (dist - pair_prev_dist_);
            pair_prev_dist_ = dist;

            const float notch = config_.pinch_pixels_per_notch;
            while (std::abs(pinch_accum_) >= notch) {
                const int32_t dir = (pinch_accum_ > 0.0f) ? 1 : -1;
                pinch_accum_ -= static_cast<float>(dir) * notch;
                const int32_t signed_delta =
                    (config_.invert_pinch_zoom ? -dir : dir) * kWheelDelta;
                out.push_back(MouseWheelAction{signed_delta});
            }
            return;
        }

        case State::ThreeFingerScroll: {
            if (contact_count_ < 3) return;
            const Vec2 centroid = ComputeCentroid();
            scroll_accum_ += (centroid.y - group_prev_centroid_.y);
            group_prev_centroid_ = centroid;

            const float notch = config_.scroll_pixels_per_notch;
            while (std::abs(scroll_accum_) >= notch) {
                const int32_t dir = (scroll_accum_ > 0.0f) ? 1 : -1;
                scroll_accum_ -= static_cast<float>(dir) * notch;
                // Dragging down pulls content down (scroll up = +WHEEL_DELTA)
                const int32_t signed_delta =
                    (config_.invert_scroll ? -dir : dir) * kWheelDelta;
                out.push_back(MouseWheelAction{signed_delta});
            }
            return;
        }
    }
}

void GestureEngine::OnPointerUp(const PointerSample& sample, ActiveModifiers mods,
                                std::vector<Action>& out) {
    Contact* c = FindContact(sample.id);
    if (c == nullptr) return;

    c->cur_pos = sample.pos;
    c->max_travel_dip = std::max(c->max_travel_dip, Length(c->cur_pos - c->start_pos));
    const uint64_t down_time = c->down_time_ms;
    const float travel = c->max_travel_dip;

    if (state_ == State::OneFingerPending && contact_count_ == 1) {
        const uint64_t elapsed = (sample.time_ms >= down_time) ? (sample.time_ms - down_time) : 0;
        if (elapsed <= config_.tap_max_ms && travel <= config_.tap_max_move_dip) {
            out.push_back(
                MouseClickAction{mods.rmb_active ? MouseButton::Right : MouseButton::Left});
        }
        RemoveContact(sample.id);
        state_ = State::Idle;
        return;
    }

    if (state_ == State::OneFingerMove && contact_count_ == 1) {
        ReleaseHeldButton(out);
        RemoveContact(sample.id);
        residual_x_ = 0.0f;
        residual_y_ = 0.0f;
        state_ = State::Idle;
        return;
    }

    if (state_ == State::TwoFingerPending && contact_count_ == 2) {
        const uint64_t elapsed = (sample.time_ms >= group_start_time_ms_)
                                     ? (sample.time_ms - group_start_time_ms_)
                                     : 0;
        const float max_pair_travel =
            std::max(contacts_[0].max_travel_dip, contacts_[1].max_travel_dip);
        if (elapsed <= config_.tap_max_ms && max_pair_travel <= config_.tap_max_move_dip) {
            out.push_back(MouseClickAction{MouseButton::Right});
        }
        RemoveContact(sample.id);
        state_ = (contact_count_ > 0) ? State::Cooldown : State::Idle;
        return;
    }

    // Any active multi-finger gesture ending: release held button and cool down
    // until all remaining fingers lift so staggered lifts don't trigger single taps.
    if (state_ == State::TwoFingerCameraDrag || state_ == State::TwoFingerPinch ||
        state_ == State::ThreeFingerScroll) {
        ReleaseHeldButton(out);
        RemoveContact(sample.id);
        residual_x_ = 0.0f;
        residual_y_ = 0.0f;
        pinch_accum_ = 0.0f;
        scroll_accum_ = 0.0f;
        state_ = (contact_count_ > 0) ? State::Cooldown : State::Idle;
        return;
    }

    RemoveContact(sample.id);
    if (contact_count_ == 0) {
        ReleaseHeldButton(out);
        state_ = State::Idle;
    }
}

void GestureEngine::OnPointerCancel(uint32_t pointer_id, std::vector<Action>& out) {
    if (FindContact(pointer_id) == nullptr) return;
    ReleaseHeldButton(out);
    RemoveContact(pointer_id);
    residual_x_ = 0.0f;
    residual_y_ = 0.0f;
    pinch_accum_ = 0.0f;
    scroll_accum_ = 0.0f;
    state_ = (contact_count_ > 0) ? State::Cooldown : State::Idle;
}

void GestureEngine::Reset(std::vector<Action>& out) {
    ReleaseHeldButton(out);
    contact_count_ = 0;
    residual_x_ = 0.0f;
    residual_y_ = 0.0f;
    pinch_accum_ = 0.0f;
    scroll_accum_ = 0.0f;
    state_ = State::Idle;
}

}  // namespace touchpath
