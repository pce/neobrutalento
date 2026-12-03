#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <string>
#include <string_view>
#include <algorithm>
#include <cmath>

#include "ui/theme.hpp"
#include "ui/ui.hpp"
#include "core/settings.hpp"
#include "core/input.hpp"
#include "core/platform.hpp"
#include "core/assets.hpp"
#include "core/str_fmt.hpp"
#include "render/pipeline.hpp"
#include "audio/playlist.hpp"

struct SettingsPanelState {
    bool open = false;
    bool dark_theme = false;
    FontPack font_pack = FontPack::BrutalistPixel;
    GameAction action_to_rebind = GameAction::COUNT;

    static constexpr const char* action_label(GameAction a) {
        switch (a) {
            case GameAction::MoveLeft:        return "LEFT";
            case GameAction::MoveRight:       return "RIGHT";
            case GameAction::MoveUp:          return "UP";
            case GameAction::MoveDown:        return "DOWN";
            case GameAction::Jump:            return "JUMP";
            case GameAction::ActionPrimary:   return "ACT 1";
            case GameAction::ActionSecondary: return "ACT 2";
            case GameAction::Pause:           return "PAUSE";
            default:                          return "";
        }
    }

    static constexpr const char* device_label(InputDevice d) {
        switch (d) {
            case InputDevice::KeyboardMouse: return "AUTO (KBD/MOUSE)";
            case InputDevice::Gamepad:       return "AUTO (GAMEPAD)";
            case InputDevice::PenTouch:      return "AUTO (TOUCH/PEN)";
        }
        return "AUTO";
    }

    static constexpr const char* quality_label(QualityPreset q) {
        switch (q) {
            case QualityPreset::Low:    return "GFX: LOW (FAST)";
            case QualityPreset::Medium: return "GFX: MEDIUM";
            case QualityPreset::High:   return "GFX: HIGH (FX)";
        }
        return "GFX: HIGH";
    }

    static constexpr const char* font_pack_label(FontPack p) {
        switch (p) {
            case FontPack::BrutalistPixel: return "FONT: BRUTAL PIXEL";
            case FontPack::TechnoMono:     return "FONT: TECHNO MONO";
            case FontPack::CyberSciFi:     return "FONT: CYBER SCI-FI";
        }
        return "FONT: BRUTAL PIXEL";
    }
};

namespace ui_panels {

// Brutalist monochrome slider widget using NeoTheme constants
inline bool themed_slider(UiContext& ui, std::string_view label, float& value, float min_v, float max_v) {
    const auto& t = ui.theme;
    Rect r = ui.next_slot(t.slider_height + 16.0f);

    if (ALLEGRO_FONT* f = t.font(FontRole::Mono)) {
        std::string txt = str_fmt("%.*s: %.2f", static_cast<int>(label.size()), label.data(), value);
        al_draw_text(f, t.ink, r.x, r.y, 0, txt.c_str());
    }

    Rect track = { r.x, r.y + 15.0f, r.w, t.slider_height };
    al_draw_filled_rectangle(track.x + t.shadow_offset, track.y + t.shadow_offset,
                             track.x + track.w + t.shadow_offset, track.y + track.h + t.shadow_offset, t.ink);
    al_draw_filled_rectangle(track.x, track.y, track.x + track.w, track.y + track.h, t.bg);

    float norm = std::clamp((value - min_v) / std::max(0.0001f, max_v - min_v), 0.0f, 1.0f);
    float fill_w = norm * track.w;
    if (fill_w > 0.0f) {
        al_draw_filled_rectangle(track.x, track.y, track.x + fill_w, track.y + track.h, t.ink);
    }
    al_draw_rectangle(track.x, track.y, track.x + track.w, track.y + track.h, t.ink, t.border_width);

    bool hovered = (ui.mouse_x >= track.x && ui.mouse_x <= track.x + track.w &&
                    ui.mouse_y >= track.y - 4.0f && ui.mouse_y <= track.y + track.h + 4.0f);
    if (hovered && ui.mouse_down) {
        float new_norm = std::clamp((ui.mouse_x - track.x) / track.w, 0.0f, 1.0f);
        value = min_v + new_norm * (max_v - min_v);
        return true;
    }
    return false;
}

// Collapsible Settings, Typography & InputMap Remapping Panel (docked top-right)
inline void draw_settings_panel(UiContext& ui, SettingsPanelState& state,
                                GameSettings& settings, InputState& input,
                                InputMap& input_map, const PlatformCaps& platform,
                                AssetManager& assets, ALLEGRO_DISPLAY* display,
                                RenderPipeline& pipeline, PlaylistEngine& audio) {
    const auto& t = ui.theme;
    const float panel_w = 320.0f;
    const float screen_w = static_cast<float>(al_get_display_width(display));

    // Complete pending key capture via InputMap::rebind_key
    if (state.action_to_rebind != GameAction::COUNT && input.last_captured_key != 0) {
        int captured = input.last_captured_key;
        input_map.rebind_key(state.action_to_rebind, captured);
        settings.keymap.bindings[static_cast<size_t>(state.action_to_rebind)] = captured;
        state.action_to_rebind = GameAction::COUNT;
        settings.save();
    }

    int button_rows = 4 + (platform.is_fullscreen_only ? 0 : 1);
    int rebind_rows = platform.has_keyboard ? 6 : 0;

    const float expanded_h = t.panel_header_height
                           + (t.button_height + t.padding) * static_cast<float>(button_rows)
                           + (t.slider_height + 16.0f + t.padding)
                           + (t.input_height + t.padding) * static_cast<float>(rebind_rows)
                           + t.padding * 2.0f;

    float panel_h = state.open ? expanded_h : (t.panel_header_height + t.padding * 2.0f);
    float x = screen_w - panel_w - 16.0f;
    float y = 16.0f;

    ui.begin_box(LayoutDir::VBox, { x, y, panel_w, panel_h });

    // 1. Collapsible Header
    if (ui.button(state.open ? "[-] SETTINGS & INPUT" : "[+] SETTINGS & INPUT", t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
        if (!state.open) {
            state.action_to_rebind = GameAction::COUNT;
            input.waiting_for_rebind = false;
        }
    }

    if (state.open) {
        // 2. Display Mode (hidden automatically on fullscreen-only platforms like iOS/tvOS)
        if (!platform.is_fullscreen_only) {
            if (ui.button(settings.fullscreen ? "DISPLAY: FULLSCREEN" : "DISPLAY: WINDOWED", t.button_height)) {
                settings.fullscreen = !settings.fullscreen;
                al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, settings.fullscreen);
                settings.save();
            }
        }

        // 3. Graphics Quality Preset
        if (ui.button(SettingsPanelState::quality_label(settings.quality), t.button_height)) {
            int next_q = (static_cast<int>(settings.quality) + 1) % 3;
            settings.quality = static_cast<QualityPreset>(next_q);
            settings.apply_quality_preset(pipeline);
            settings.save();
        }

        // 4. Theme Polarity Swap (Paper vs. Dark Ink)
        if (ui.button(state.dark_theme ? "THEME: DARK INK" : "THEME: PAPER WHITE", t.button_height)) {
            state.dark_theme = !state.dark_theme;
            if (state.dark_theme) {
                ui.theme.bg     = al_map_rgb(17, 17, 17);
                ui.theme.ink    = al_map_rgb(244, 244, 240);
                ui.theme.accent = al_map_rgb(55, 55, 52);
            } else {
                ui.theme.bg     = al_map_rgb(244, 244, 240);
                ui.theme.ink    = al_map_rgb(17, 17, 17);
                ui.theme.accent = al_map_rgb(210, 210, 205);
            }
        }

        // 5. Live Font Pack Switcher
        if (ui.button(SettingsPanelState::font_pack_label(state.font_pack), t.button_height)) {
            int next_fp = (static_cast<int>(state.font_pack) + 1) % 3;
            state.font_pack = static_cast<FontPack>(next_fp);
            ui.theme.load_font_pack(assets, state.font_pack);
            ui.font = ui.theme.font(FontRole::Body);
        }

        // 6. Master Volume Slider
        if (themed_slider(ui, "VOLUME", settings.master_volume, 0.0f, 1.0f)) {
            audio.set_volume(settings.master_volume);
        }

        // 7. Active Input Device Auto-Select / Lock
        std::string dev_btn = str_fmt("IN: %s",
            input.auto_switch ? SettingsPanelState::device_label(input.active_device) : "LOCKED DEVICE");
        if (ui.button(dev_btn, t.button_height, FontRole::Mono)) {
            input.auto_switch = !input.auto_switch;
        }

        // 8. Live Key-Remapping Rows via InputMap::primary_key & InputMap::rebind_key
        if (platform.has_keyboard) {
            constexpr GameAction remappable[] = {
                GameAction::MoveLeft, GameAction::MoveRight,
                GameAction::Jump, GameAction::ActionPrimary,
                GameAction::ActionSecondary, GameAction::Pause
            };

            for (GameAction act : remappable) {
                bool is_waiting = (state.action_to_rebind == act);
                int keycode = input_map.primary_key(act);
                const char* key_str = (keycode > 0) ? al_keycode_to_name(keycode) : "UNBOUND";
                std::string label = is_waiting
                    ? str_fmt("%s: [PRESS KEY...]", SettingsPanelState::action_label(act))
                    : str_fmt("%s: [%s]", SettingsPanelState::action_label(act), key_str);

                if (ui.button(label, t.input_height, FontRole::Mono)) {
                    state.action_to_rebind = act;
                    input.waiting_for_rebind = true;
                }
            }
        }
    }

    ui.end_box();
}

} // namespace ui_panels
