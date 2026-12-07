// @tag: UI PANEL // SETTINGS
// @title: ui_panels::draw_settings_panel
// @desc: Collapsible runtime settings, polarity theme switcher, font pack & InputMap remapper.
#pragma once

#include <allegro5/allegro.h>
#include <string>
#include <string_view>

#include "ui/ui.hpp"
#include "ui/elements/button.hpp"
#include "ui/elements/slider.hpp"
#include "core/settings.hpp"
#include "core/input.hpp"
#include "core/platform.hpp"
#include "core/assets.hpp"
#include "core/str_fmt.hpp"
#include "render/pipeline.hpp"
#include "audio/playlist.hpp"

/// Persistent UI state for the top-right Settings & Input remapping panel.
struct SettingsPanelState {
    bool open = false;
    bool dark_theme = false;
    FontPack font_pack = FontPack::BrutalistPixel;
    input::Action action_to_rebind = input::Action::COUNT;

    static constexpr const char* action_label(input::Action a) {
        switch (a) {
            case input::Action::MoveLeft:        return "LEFT";
            case input::Action::MoveRight:       return "RIGHT";
            case input::Action::MoveUp:          return "UP";
            case input::Action::MoveDown:        return "DOWN";
            case input::Action::Jump:            return "JUMP";
            case input::Action::ActionPrimary:   return "ACT 1";
            case input::Action::ActionSecondary: return "ACT 2";
            case input::Action::Pause:           return "PAUSE";
            default:                             return "";
        }
    }

    static constexpr const char* device_label(input::Device d) {
        switch (d) {
            case input::Device::KeyboardMouse: return "AUTO (KBD/MOUSE)";
            case input::Device::Gamepad:       return "AUTO (GAMEPAD)";
            case input::Device::PenTouch:      return "AUTO (TOUCH/PEN)";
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

/// Draws the collapsible top-right Settings, Typography & Key-Remapping panel.
/// Binds directly to `settings.keymap` (`input::Map`) and adapts rows to `PlatformCaps`.
inline void draw_settings_panel(ui::State& ui, SettingsPanelState& state,
                                GameSettings& settings, input::State& input,
                                const PlatformCaps& platform, AssetManager& assets,
                                ALLEGRO_DISPLAY* display, RenderPipeline& pipeline,
                                PlaylistEngine& audio) {
    const auto& t = ui.theme;
    const float panel_w  = 320.0f;
    const float screen_w = static_cast<float>(al_get_display_width(display));

    if (state.action_to_rebind != input::Action::COUNT && input.last_captured_key != 0) {
        settings.keymap.rebind_key(state.action_to_rebind, input.last_captured_key);
        state.action_to_rebind = input::Action::COUNT;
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
    ui::begin_box(ui, ui::LayoutDir::VBox, { screen_w - panel_w - 16.0f, 16.0f, panel_w, panel_h });

    if (ui::button(ui, state.open ? "[-] SETTINGS & INPUT" : "[+] SETTINGS & INPUT", t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
        if (!state.open) {
            state.action_to_rebind = input::Action::COUNT;
            input.waiting_for_rebind = false;
        }
    }

    if (state.open) {
        if (!platform.is_fullscreen_only) {
            if (ui::button(ui, settings.fullscreen ? "DISPLAY: FULLSCREEN" : "DISPLAY: WINDOWED", t.button_height)) {
                settings.fullscreen = !settings.fullscreen;
                al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, settings.fullscreen);
                settings.save();
            }
        }

        if (ui::button(ui, SettingsPanelState::quality_label(settings.quality), t.button_height)) {
            settings.quality = static_cast<QualityPreset>((static_cast<int>(settings.quality) + 1) % 3);
            settings.apply_quality_preset(pipeline);
            settings.save();
        }

        if (ui::button(ui, state.dark_theme ? "THEME: DARK INK" : "THEME: PAPER WHITE", t.button_height)) {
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

        if (ui::button(ui, SettingsPanelState::font_pack_label(state.font_pack), t.button_height)) {
            state.font_pack = static_cast<FontPack>((static_cast<int>(state.font_pack) + 1) % 3);
            ui.theme.load_font_pack(assets, state.font_pack);
            ui.font = ui.theme.font(FontRole::Body);
        }

        if (ui::slider(ui, "VOLUME", settings.master_volume, 0.0f, 1.0f)) {
            audio.set_volume(settings.master_volume);
        }

        std::string dev_btn = str_fmt("IN: %s",
            input.auto_switch ? SettingsPanelState::device_label(input.active_device) : "LOCKED DEVICE");
        if (ui::button(ui, dev_btn, t.button_height, FontRole::Mono)) {
            input.auto_switch = !input.auto_switch;
        }

        if (platform.has_keyboard) {
            constexpr input::Action remappable[] = {
                input::Action::MoveLeft, input::Action::MoveRight,
                input::Action::Jump, input::Action::ActionPrimary,
                input::Action::ActionSecondary, input::Action::Pause
            };

            for (input::Action act : remappable) {
                bool is_waiting = (state.action_to_rebind == act);
                int keycode = settings.keymap.primary_key(act);
                const char* key_str = (keycode > 0) ? al_keycode_to_name(keycode) : "UNBOUND";
                std::string label = is_waiting
                    ? str_fmt("%s: [PRESS KEY...]", SettingsPanelState::action_label(act))
                    : str_fmt("%s: [%s]", SettingsPanelState::action_label(act), key_str);

                if (ui::button(ui, label, t.input_height, FontRole::Mono)) {
                    state.action_to_rebind = act;
                    input.waiting_for_rebind = true;
                }
            }
        }
    }

    ui::end_box(ui);
}

} // namespace ui_panels
