// @tag: STREETBALL UI // OVERLAY TABS
// @title: streetball_ui::draw_break_overlay
// @desc: Goal celebration banner and tabbed Halftime / Timeout overlay featuring Match Stats and a 16x16 Team Pixel-Art Editor.
#pragma once

#include <string>
#include "ui/ui.hpp"
#include "ui/elements/button.hpp"
#include "ui/elements/number_stepper.hpp"
#include "ui/elements/toggle_matrix.hpp"
#include "core/str_fmt.hpp"
#include "game.hpp"

/// Persistent UI state for the tabbed Halftime / Timeout overlay.
struct OverlayTabsState {
    int active_tab = 0;      // 0 = Match Stats, 1 = 16x16 Team Pixel-Art & Physics Editor
    int selected_team = 0;   // 0 = HOME, 1 = AWAY
    bool paint_brush = true; // Cached stroke polarity while drag-painting pixels
};

namespace streetball_ui {

/// Renders either the timed post-goal banner (`MatchPhase::GoalBreak`) or the interactive
/// tabbed Halftime / Timeout overlay (`MatchPhase::Halftime`).
/// @param ui Active UI frame state.
/// @param tabs Persistent tab selection and pixel-brush state.
/// @param game Mutable match state and team profiles.
/// @param view_w Current viewport width in pixels.
/// @param view_h Current viewport height in pixels.
/// @return `true` when team physics or pixel-art attributes were modified and should sync to ECS entities.
inline bool draw_break_overlay(ui::State& ui, OverlayTabsState& tabs,
                               StreetballGameState& game, float view_w, float view_h) {
    // 1. Timed Goal Celebration Banner
    if (game.phase == MatchPhase::GoalBreak) {
        const float bw = 340.0f;
        const float bh = 62.0f;
        ui::begin_box(ui, ui::LayoutDir::VBox, { (view_w - bw) * 0.5f, 94.0f, bw, bh });
        ui::button(ui, game.banner_text, 40.0f, FontRole::Display, false);
        ui::end_box(ui);
        return false;
    }

    // 2. Interactive Tabbed Halftime / Timeout Modal
    if (game.phase != MatchPhase::Halftime) return false;

    bool apply_to_world = false;
    const float w = 448.0f;
    const float h = 476.0f;
    const float x = (view_w - w) * 0.5f;
    const float y = (view_h - h) * 0.5f;

    ui::begin_box(ui, ui::LayoutDir::VBox, { x, y, w, h });
    ui::button(ui, game.banner_text, 34.0f, FontRole::Title, false);

    // Tab Switcher Header Row
    ui::Rect tab_row = ui::next_slot(ui, 32.0f);
    float tab_w = (tab_row.w - ui.theme.gap) * 0.5f;
    ui::begin_box(ui, ui::LayoutDir::HBox, tab_row, false);
    if (ui::button(ui, tabs.active_tab == 0 ? "[* MATCH STATS *]" : "MATCH STATS", tab_w, FontRole::Mono)) {
        tabs.active_tab = 0;
    }
    if (ui::button(ui, tabs.active_tab == 1 ? "[* TEAM EDITOR *]" : "TEAM EDITOR", tab_w, FontRole::Mono)) {
        tabs.active_tab = 1;
    }
    ui::end_box(ui);

    if (tabs.active_tab == 0) {
        // Tab 0: Live Match Telemetry & 1P/2P Mode Toggle
        ui::button(ui, str_fmt("SCORE:  HOME %02d  -  %02d AWAY", game.teams[0].score, game.teams[1].score), 32.0f, FontRole::Mono, false);
        ui::button(ui, str_fmt("SHOTS:  HOME %02d  -  %02d AWAY", game.teams[0].shots, game.teams[1].shots), 32.0f, FontRole::Mono, false);
        ui::button(ui, str_fmt("STEALS: HOME %02d  -  %02d AWAY", game.teams[0].steals, game.teams[1].steals), 32.0f, FontRole::Mono, false);

        const char* mode_lbl = game.p2_active ? "MODE: 2P CO-OP / VS (SWITCH)" : "MODE: 1P + TEAM AI (SWITCH)";
        if (ui::button(ui, mode_lbl, 34.0f, FontRole::Mono)) {
            game.p2_active = !game.p2_active;
        }
    } else {
        // Tab 1: Live 16x16 Pixel-Art Actor Matrix & Number-Stepper Attribute Tuning
        TeamProfile& team = game.teams[tabs.selected_team];

        if (ui::button(ui, str_fmt("EDITING TEAM: %s (SWITCH)", team.name.c_str()), 30.0f, FontRole::Mono)) {
            tabs.selected_team = 1 - tabs.selected_team;
        }

        if (ui::toggle_matrix(ui, "team_sprite_16x16", team.sprite, 204.0f, &tabs.paint_brush)) {
            apply_to_world = true;
        }

        // Pixel Utility Actions Row (Mirror / Clear / Reset Preset)
        ui::Rect util_row = ui::next_slot(ui, 28.0f);
        float uw = (util_row.w - ui.theme.gap * 2.0f) / 3.0f;
        ui::begin_box(ui, ui::LayoutDir::HBox, util_row, false);
        if (ui::button(ui, "MIRROR X", uw, FontRole::Mono)) {
            team.sprite.mirror_horizontal();
            apply_to_world = true;
        }
        if (ui::button(ui, "CLEAR", uw, FontRole::Mono)) {
            team.sprite.clear();
            apply_to_world = true;
        }
        if (ui::button(ui, "PRESET", uw, FontRole::Mono)) {
            team.sprite = ui::SpriteMatrix16::make_athlete();
            apply_to_world = true;
        }
        ui::end_box(ui);

        if (ui::number_stepper(ui, "SPEED", team.move_speed, 180.0f, 520.0f, 10.0f, 28.0f)) {
            apply_to_world = true;
        }
        if (ui::number_stepper(ui, "KICK", team.kick_power, 400.0f, 1200.0f, 20.0f, 28.0f)) {
            apply_to_world = true;
        }
    }

    if (ui::button(ui, "[ RESUME MATCH ]", 38.0f, FontRole::Title)) {
        game.phase = MatchPhase::Playing;
        apply_to_world = true;
    }

    ui::end_box(ui);
    return apply_to_world;
}

} // namespace streetball_ui
