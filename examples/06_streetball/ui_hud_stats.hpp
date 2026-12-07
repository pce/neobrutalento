// @tag: STREETBALL UI // HUD
// @title: streetball_ui::draw_live_hud
// @desc: Minimal top-center live scoreboard displaying Home/Away scores, match clock, period, and quick timeout trigger.
#pragma once

#include <string>
#include "ui/ui.hpp"
#include "ui/elements/button.hpp"
#include "core/str_fmt.hpp"
#include "game.hpp"

namespace streetball_ui {

/// Renders the docked top-center live scoreboard and period clock.
/// Clicking the scoreboard triggers an immediate tactical timeout (`MatchPhase::Halftime`).
/// @param ui Active UI frame state.
/// @param game Mutable match state holding scores, period, and remaining clock seconds.
/// @param view_w Current viewport width in pixels for horizontal centering.
inline void draw_live_hud(ui::State& ui, StreetballGameState& game, float view_w) {
    const float hud_w = 380.0f;
    const float hud_h = 66.0f;

    ui::begin_box(ui, ui::LayoutDir::VBox, { (view_w - hud_w) * 0.5f, 14.0f, hud_w, hud_h });

    int total_secs = static_cast<int>(game.clock_seconds);
    int mins       = total_secs / 60;
    int secs       = total_secs % 60;

    std::string score_line = str_fmt("HOME %02d  [%02d:%02d P%d]  %02d AWAY",
                                     game.teams[0].score, mins, secs, game.period, game.teams[1].score);

    if (ui::button(ui, score_line, 42.0f, FontRole::Title) && game.phase == MatchPhase::Playing) {
        game.banner_text = "TIMEOUT // TACTICS & SPRITE LAB";
        game.phase = MatchPhase::Halftime;
    }

    ui::end_box(ui);
}

} // namespace streetball_ui
