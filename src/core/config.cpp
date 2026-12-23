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

#include "core/config.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace touchpath {

namespace {

std::string_view Trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

std::string ToLowerAscii(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return out;
}

std::string ToUpperAscii(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }
    return out;
}

bool ParseBool(std::string_view val, bool fallback) {
    const std::string lower = ToLowerAscii(Trim(val));
    if (lower == "true" || lower == "1" || lower == "yes" || lower == "on") return true;
    if (lower == "false" || lower == "0" || lower == "no" || lower == "off") return false;
    return fallback;
}

float ParseFloat(std::string_view val, float fallback, float min_v, float max_v) {
    val = Trim(val);
    if (val.empty()) return fallback;
    try {
        size_t idx = 0;
        const std::string copy(val);
        float parsed = std::stof(copy, &idx);
        if (idx == 0 || !std::isfinite(parsed)) return fallback;
        return std::clamp(parsed, min_v, max_v);
    } catch (...) {
        return fallback;
    }
}

uint32_t ParseUint(std::string_view val, uint32_t fallback, uint32_t min_v, uint32_t max_v) {
    val = Trim(val);
    uint32_t parsed = 0;
    const auto [ptr, ec] = std::from_chars(val.data(), val.data() + val.size(), parsed);
    if (ec != std::errc{} || ptr != val.data() + val.size()) return fallback;
    return std::clamp(parsed, min_v, max_v);
}

std::vector<std::string> SplitCsv(std::string_view val) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos <= val.size()) {
        const size_t comma = val.find(',', pos);
        const std::string_view part =
            (comma == std::string_view::npos) ? val.substr(pos) : val.substr(pos, comma - pos);
        const std::string_view trimmed = Trim(part);
        if (!trimmed.empty()) {
            out.emplace_back(trimmed);
        }
        if (comma == std::string_view::npos) break;
        pos = comma + 1;
    }
    return out;
}

std::string JoinCsv(const std::vector<std::string>& items) {
    std::string out;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) out += ", ";
        out += items[i];
    }
    return out;
}

}  // namespace

uint16_t ParseKeyName(std::string_view name) {
    const std::string upper = ToUpperAscii(Trim(name));
    if (upper.empty()) return 0;

    if (upper == "ESC" || upper == "ESCAPE") return vk::kEscape;
    if (upper == "SPACE" || upper == "SPC") return vk::kSpace;
    if (upper == "TAB") return vk::kTab;
    if (upper == "ENTER" || upper == "RETURN") return vk::kReturn;
    if (upper == "BACKSPACE" || upper == "BACK") return vk::kBack;
    if (upper == "SHIFT" || upper == "LSHIFT") return vk::kLShift;
    if (upper == "CTRL" || upper == "CONTROL" || upper == "LCTRL") return vk::kLControl;
    if (upper == "ALT" || upper == "LALT") return vk::kLAlt;

    if (upper.size() == 1) {
        const char c = upper[0];
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) {
            return static_cast<uint16_t>(c);
        }
    }

    if (upper.size() >= 2 && upper[0] == 'F') {
        uint32_t num = 0;
        const auto [ptr, ec] = std::from_chars(upper.data() + 1, upper.data() + upper.size(), num);
        if (ec == std::errc{} && ptr == upper.data() + upper.size() && num >= 1 && num <= 12) {
            return static_cast<uint16_t>(vk::kF1 + (num - 1));
        }
    }

    // Raw hex fallback, e.g. 0x70
    if (upper.size() > 2 && upper[0] == '0' && upper[1] == 'X') {
        uint32_t hex = 0;
        const auto [ptr, ec] =
            std::from_chars(upper.data() + 2, upper.data() + upper.size(), hex, 16);
        if (ec == std::errc{} && ptr == upper.data() + upper.size() && hex > 0 && hex <= 0xFF) {
            return static_cast<uint16_t>(hex);
        }
    }

    return 0;
}

std::string FormatKeyName(uint16_t vk_code) {
    if (vk_code == vk::kEscape) return "ESC";
    if (vk_code == vk::kSpace) return "SPACE";
    if (vk_code == vk::kTab) return "TAB";
    if (vk_code == vk::kReturn) return "ENTER";
    if (vk_code == vk::kBack) return "BACKSPACE";
    if (vk_code == vk::kLShift) return "SHIFT";
    if (vk_code == vk::kLControl) return "CTRL";
    if (vk_code == vk::kLAlt) return "ALT";
    if (vk_code >= vk::kF1 && vk_code <= vk::kF12) {
        return "F" + std::to_string(1 + (vk_code - vk::kF1));
    }
    if ((vk_code >= '0' && vk_code <= '9') || (vk_code >= 'A' && vk_code <= 'Z')) {
        return std::string(1, static_cast<char>(vk_code));
    }
    std::ostringstream oss;
    oss << "0x" << std::uppercase << std::hex << vk_code;
    return oss.str();
}

const char* PadModeLabel(PadMode mode) noexcept {
    switch (mode) {
        case PadMode::Docked: return "DOCK";
        case PadMode::Fullscreen: return "FULL";
        case PadMode::Off: return "OFF";
    }
    return "DOCK";
}

PadMode NextPadMode(PadMode mode) noexcept {
    switch (mode) {
        case PadMode::Docked: return PadMode::Fullscreen;
        case PadMode::Fullscreen: return PadMode::Off;
        case PadMode::Off: return PadMode::Docked;
    }
    return PadMode::Docked;
}

Config ParseIni(std::string_view ini_text) {
    Config cfg;
    std::string section;
    bool saw_custom_keys = false;
    std::vector<CustomKeyButton> parsed_keys;

    size_t line_start = 0;
    while (line_start <= ini_text.size()) {
        const size_t nl = ini_text.find('\n', line_start);
        std::string_view line = (nl == std::string_view::npos)
                                    ? ini_text.substr(line_start)
                                    : ini_text.substr(line_start, nl - line_start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        line = Trim(line);

        if (!line.empty() && line.front() != '#' && line.front() != ';') {
            if (line.front() == '[' && line.back() == ']') {
                section = ToLowerAscii(Trim(line.substr(1, line.size() - 2)));
            } else {
                const size_t eq = line.find('=');
                if (eq != std::string_view::npos) {
                    const std::string key = ToLowerAscii(Trim(line.substr(0, eq)));
                    const std::string_view val = Trim(line.substr(eq + 1));

                    if (section == "target") {
                        if (key == "processes") {
                            auto list = SplitCsv(val);
                            if (!list.empty()) cfg.target_processes = std::move(list);
                        } else if (key == "title_prefixes") {
                            auto list = SplitCsv(val);
                            if (!list.empty()) cfg.target_title_prefixes = std::move(list);
                        } else if (key == "attach_mode") {
                            const std::string lower = ToLowerAscii(val);
                            if (lower == "always" || lower == "always_visible") {
                                cfg.attach_mode = AttachMode::AlwaysVisible;
                            } else if (lower == "auto" || lower == "auto_target") {
                                cfg.attach_mode = AttachMode::AutoTarget;
                            }
                        }
                    } else if (section == "trackpad") {
                        if (key == "initial_mode") {
                            const std::string lower = ToLowerAscii(val);
                            if (lower == "dock" || lower == "docked") {
                                cfg.initial_pad_mode = PadMode::Docked;
                            } else if (lower == "full" || lower == "fullscreen") {
                                cfg.initial_pad_mode = PadMode::Fullscreen;
                            } else if (lower == "off") {
                                cfg.initial_pad_mode = PadMode::Off;
                            }
                        } else if (key == "pointer_sensitivity") {
                            cfg.pointer_sensitivity = ParseFloat(val, cfg.pointer_sensitivity, 0.25f, 5.0f);
                        } else if (key == "pointer_acceleration") {
                            cfg.pointer_acceleration = ParseFloat(val, cfg.pointer_acceleration, 0.0f, 2.0f);
                        } else if (key == "camera_sensitivity") {
                            cfg.camera_sensitivity = ParseFloat(val, cfg.camera_sensitivity, 0.25f, 4.0f);
                        } else if (key == "pinch_pixels_per_notch") {
                            cfg.pinch_pixels_per_notch = ParseFloat(val, cfg.pinch_pixels_per_notch, 8.0f, 120.0f);
                        } else if (key == "scroll_pixels_per_notch") {
                            cfg.scroll_pixels_per_notch = ParseFloat(val, cfg.scroll_pixels_per_notch, 8.0f, 120.0f);
                        } else if (key == "invert_pinch_zoom") {
                            cfg.invert_pinch_zoom = ParseBool(val, cfg.invert_pinch_zoom);
                        } else if (key == "invert_scroll") {
                            cfg.invert_scroll = ParseBool(val, cfg.invert_scroll);
                        } else if (key == "tap_max_ms") {
                            cfg.tap_max_ms = ParseUint(val, cfg.tap_max_ms, 80, 600);
                        } else if (key == "tap_max_move_dip") {
                            cfg.tap_max_move_dip = ParseFloat(val, cfg.tap_max_move_dip, 4.0f, 40.0f);
                        } else if (key == "modifier_latch_max_ms") {
                            cfg.modifier_latch_max_ms = ParseUint(val, cfg.modifier_latch_max_ms, 80, 600);
                        }
                    } else if (section == "hud") {
                        if (key == "left_handed") {
                            cfg.left_handed = ParseBool(val, cfg.left_handed);
                        } else if (key == "rail_opacity") {
                            cfg.rail_opacity = ParseFloat(val, cfg.rail_opacity, 0.35f, 1.0f);
                        } else if (key == "dock_pad_width_dip") {
                            cfg.dock_pad_width_dip = ParseFloat(val, cfg.dock_pad_width_dip, 130.0f, 520.0f);
                        } else if (key == "dock_pad_height_dip") {
                            cfg.dock_pad_height_dip = ParseFloat(val, cfg.dock_pad_height_dip, 110.0f, 420.0f);
                        } else if (key == "dock_pad_x_norm") {
                            const float raw = ParseFloat(val, -1.0f, -1.0f, 1.0f);
                            cfg.dock_pad_x_norm = (raw < 0.0f) ? -1.0f : raw;
                        } else if (key == "dock_pad_y_norm") {
                            const float raw = ParseFloat(val, -1.0f, -1.0f, 1.0f);
                            cfg.dock_pad_y_norm = (raw < 0.0f) ? -1.0f : raw;
                        } else if (key == "fullscreen_top_inset_dip") {
                            cfg.fullscreen_top_inset_dip = ParseFloat(val, cfg.fullscreen_top_inset_dip, 0.0f, 96.0f);
                        }
                    } else if (section == "hotkeys") {
                        saw_custom_keys = true;
                        const uint16_t vk_code = ParseKeyName(val);
                        const std::string_view label_raw = Trim(line.substr(0, eq));
                        if (vk_code != 0 && !label_raw.empty() && parsed_keys.size() < 8) {
                            parsed_keys.push_back({std::string(label_raw.substr(0, 6)), vk_code});
                        }
                    }
                }
            }
        }

        if (nl == std::string_view::npos) break;
        line_start = nl + 1;
    }

    if (saw_custom_keys && !parsed_keys.empty()) {
        cfg.custom_keys = std::move(parsed_keys);
    }

    return cfg;
}

std::string SerializeIni(const Config& cfg) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    oss << "# TouchPath configuration\n"
        << "# Edit while closed or click 'Reload Config' from the tray icon.\n\n"
        << "[target]\n"
        << "processes = " << JoinCsv(cfg.target_processes) << "\n"
        << "title_prefixes = " << JoinCsv(cfg.target_title_prefixes) << "\n"
        << "attach_mode = "
        << (cfg.attach_mode == AttachMode::AlwaysVisible ? "always" : "auto") << "\n\n";

    oss << "[trackpad]\n"
        << "initial_mode = "
        << (cfg.initial_pad_mode == PadMode::Fullscreen
                ? "fullscreen"
                : (cfg.initial_pad_mode == PadMode::Off ? "off" : "docked"))
        << "\n"
        << "pointer_sensitivity = " << cfg.pointer_sensitivity << "\n"
        << "pointer_acceleration = " << cfg.pointer_acceleration << "\n"
        << "camera_sensitivity = " << cfg.camera_sensitivity << "\n"
        << "pinch_pixels_per_notch = " << cfg.pinch_pixels_per_notch << "\n"
        << "scroll_pixels_per_notch = " << cfg.scroll_pixels_per_notch << "\n"
        << "invert_pinch_zoom = " << (cfg.invert_pinch_zoom ? "true" : "false") << "\n"
        << "invert_scroll = " << (cfg.invert_scroll ? "true" : "false") << "\n"
        << "tap_max_ms = " << cfg.tap_max_ms << "\n"
        << "tap_max_move_dip = " << cfg.tap_max_move_dip << "\n"
        << "modifier_latch_max_ms = " << cfg.modifier_latch_max_ms << "\n\n";

    oss << "[hud]\n"
        << "left_handed = " << (cfg.left_handed ? "true" : "false") << "\n"
        << "rail_opacity = " << cfg.rail_opacity << "\n"
        << "dock_pad_width_dip = " << cfg.dock_pad_width_dip << "\n"
        << "dock_pad_height_dip = " << cfg.dock_pad_height_dip << "\n"
        << "dock_pad_x_norm = " << cfg.dock_pad_x_norm << "\n"
        << "dock_pad_y_norm = " << cfg.dock_pad_y_norm << "\n"
        << "fullscreen_top_inset_dip = " << cfg.fullscreen_top_inset_dip << "\n\n";

    oss << "[hotkeys]\n"
        << "# Label = VirtualKey (F1-F12, ESC, SPACE, TAB, A-Z, 0-9)\n";
    for (const auto& btn : cfg.custom_keys) {
        oss << btn.label << " = " << FormatKeyName(btn.vk) << "\n";
    }

    return oss.str();
}

}  // namespace touchpath
