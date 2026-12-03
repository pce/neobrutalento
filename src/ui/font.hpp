#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <cstdint>
#include "core/assets.hpp"

enum class FontRole : uint8_t {
    Body,     // Standard UI controls, buttons, sliders (e.g. Silkscreen-Regular / IBMPlexMono)
    Title,    // Panel headers & section titles (e.g. MajorMonoDisplay / Silkscreen-Bold)
    Mono,     // Numeric readouts, FPS, coordinates, audio timecodes (e.g. ShareTechMono / JetBrainsMono)
    Display   // Big game-over / goal / score banners (e.g. PressStart2P / SpaceMono-Bold)
};

enum class FontPack : uint8_t {
    BrutalistPixel, // Silkscreen + PressStart2P + ShareTechMono
    TechnoMono,     // IBMPlexMono + MajorMonoDisplay + SpaceMono
    CyberSciFi      // VT323 + Silkscreen-Bold + ShareTechMono + Micro5
};

struct ThemeFonts {
    ALLEGRO_FONT* body    = nullptr;
    ALLEGRO_FONT* title   = nullptr;
    ALLEGRO_FONT* mono    = nullptr;
    ALLEGRO_FONT* display = nullptr;

    ALLEGRO_FONT* get(FontRole role = FontRole::Body) const {
        switch (role) {
            case FontRole::Title:   return title   ? title   : body;
            case FontRole::Mono:    return mono    ? mono    : body;
            case FontRole::Display: return display ? display : (title ? title : body);
            case FontRole::Body:
            default:                return body;
        }
    }

    void load_pack(AssetManager& assets, FontPack pack = FontPack::BrutalistPixel,
                   int body_sz = 14, int title_sz = 18, int mono_sz = 13, int display_sz = 26) {
        switch (pack) {
            case FontPack::BrutalistPixel:
                body    = assets.get_font("fonts/pixel/Silkscreen-Regular.ttf", body_sz);
                title   = assets.get_font("fonts/techno/MajorMonoDisplay-Regular.ttf", title_sz);
                mono    = assets.get_font("fonts/techno/ShareTechMono-Regular.ttf", mono_sz);
                display = assets.get_font("fonts/pixel/PressStart2P-Regular.ttf", display_sz);
                break;
            case FontPack::TechnoMono:
                body    = assets.get_font("fonts/techno/IBMPlexMono-Regular.ttf", body_sz);
                title   = assets.get_font("fonts/techno/MajorMonoDisplay-Regular.ttf", title_sz);
                mono    = assets.get_font("fonts/techno/SpaceMono-Bold.ttf", mono_sz);
                display = assets.get_font("fonts/techno/IBMPlexMono-Bold.ttf", display_sz);
                break;
            case FontPack::CyberSciFi:
                body    = assets.get_font("fonts/pixel/VT323-Regular.ttf", body_sz + 4);
                title   = assets.get_font("fonts/pixel/Silkscreen-Bold.ttf", title_sz);
                mono    = assets.get_font("fonts/techno/ShareTechMono-Regular.ttf", mono_sz);
                display = assets.get_font("fonts/pixel/Micro5-Regular.ttf", display_sz + 8);
                break;
        }
    }
};
