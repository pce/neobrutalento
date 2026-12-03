#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <vector>
#include <string>
#include <string_view>

#include "font.hpp"
#include "theme.hpp"
#include "core/input.hpp"

enum class LayoutDir { VBox, HBox };

struct Rect {
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};

struct UiContext {
    NeoTheme theme;
    ALLEGRO_FONT* font = nullptr;
    
    // Input State
    float mouse_x = 0.0f, mouse_y = 0.0f;
    bool mouse_down = false, mouse_clicked = false;
    char typed_char = 0;
    bool backspace = false;

    // Layout Stack
    struct Container { LayoutDir dir; Rect bounds; float cursor; };
    std::vector<Container> stack;

    // Collapsible HUD State
    bool panel_collapsed = false;

    void begin_box(LayoutDir dir, Rect r, bool draw_card = true);
    void end_box();
    Rect next_slot(float size);

    // Theme-aware Components
    void title_label(std::string_view text, float size = 0.0f);
    bool button(std::string_view label, float size = 36.0f, FontRole role = FontRole::Body);
    void playlist_view(const std::vector<std::string>& tracks, int& current_idx, bool& is_playing);
};
