#pragma once
#include <string>
#include <array>
#include "ui/elements/toggle_matrix.hpp"

enum class MatchPhase : uint8_t {
    Playing,
    GoalBreak,  // Brief 2.2s celebration overlay after a score
    Halftime    // Interactive tabbed overlay (Match Stats + 16x16 Team Pixel-Art Editor)
};

struct TeamProfile {
    std::string name;
    int score = 0;
    int shots = 0;
    int steals = 0;
    float move_speed = 310.0f;
    float kick_power = 740.0f;
    ui::SpriteMatrix16 sprite = ui::SpriteMatrix16::make_athlete();
};

struct StreetballGameState {
    static constexpr float PITCH_HALF_W = 540.0f;
    static constexpr float PITCH_HALF_H = 310.0f;
    static constexpr float GOAL_HALF_H  = 82.0f;

    MatchPhase phase = MatchPhase::Playing;
    int period = 1;
    float clock_seconds = 60.0f; // 60s halves -> triggers Halftime overlay automatically
    float break_timer = 0.0f;
    bool p2_active = false;
    std::string banner_text;

    std::array<TeamProfile, 2> teams = {{
        { "HOME", 0, 0, 0, 310.0f, 740.0f, ui::SpriteMatrix16::make_athlete() },
        { "AWAY", 0, 0, 0, 310.0f, 740.0f, ui::SpriteMatrix16::make_athlete() }
    }};

    bool is_paused_for_overlay() const {
        return phase == MatchPhase::Halftime;
    }

    void record_goal(int scoring_team_idx) {
        TeamProfile& scorer = teams[scoring_team_idx];
        ++scorer.score;
        ++scorer.shots;
        banner_text = scorer.name + " SCORES!";
        phase = MatchPhase::GoalBreak;
        break_timer = 1.8f;
    }

    void update_clock(float dt) {
        if (phase == MatchPhase::GoalBreak) {
            break_timer -= dt;
            if (break_timer <= 0.0f) phase = MatchPhase::Playing;
            return;
        }
        if (phase != MatchPhase::Playing) return;

        clock_seconds -= dt;
        if (clock_seconds <= 0.0f) {
            clock_seconds = 60.0f;
            banner_text = (period == 1) ? "HALFTIME // TACTICS & SPRITE LAB" : "FULLTIME // OVERTIME SETUP";
            ++period;
            phase = MatchPhase::Halftime;
        }
    }
};
