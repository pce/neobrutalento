#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <cstdint>
#include "ui/font.hpp"

struct NeoTheme {
    ALLEGRO_COLOR bg     = al_map_rgb(244, 244, 240); // Off-White Papier
    ALLEGRO_COLOR ink    = al_map_rgb(17, 17, 17);    // Hartes Schwarz
    ALLEGRO_COLOR accent = al_map_rgb(210, 210, 205); // Monochrom Hover/Active
    float border_width = 2.0f;
    float shadow_offset = 4.0f;
    float padding = 8.0f;
    float panel_header_height = 44.0f;
    float button_height = 36.0f;
    float slider_height = 20.0f;
    float input_height = 30.0f;
    float gap = 12.0f;
    
    ThemeFonts fonts;
    
    // Helper: Always returns a valid font pointer (falls back to body if a role isn't set)
    ALLEGRO_FONT* font(FontRole role = FontRole::Body) const {
        return fonts.get(role);
    }
    
    // Load a cohesive font pack from assets/fonts/ via AssetManager
    void load_font_pack(AssetManager& assets, FontPack pack = FontPack::BrutalistPixel) {
        fonts.load_pack(assets, pack);
    }

    // Helper: Returns ink color for normal state, accent for hover/active
    ALLEGRO_COLOR get_color(bool hovered, bool pressed) const {
        return hovered ? accent : ink;
    }
};
