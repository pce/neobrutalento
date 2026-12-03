#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <string>
#include <string_view>
// #include <format> // Disabled for cross-platform compatibility - use str_fmt instead
// // #include <format> // Disabled for cross-platform compatibility - use str_fmt instead // Disabled for cross-platform compatibility - use str_fmt instead
#include <algorithm>
#include <cmath>

#include "ui/theme.hpp"
#include "ui/ui.hpp"
#include "audio/playlist.hpp"
#include "audio/collections.hpp"
#include "audio/layers.hpp"
#include "core/assets.hpp"

struct AudioPanelState {
    bool open = false;
    int scroll_offset = 0;
    static constexpr int max_visible_tracks = 5;

    static constexpr std::string_view layer_short_name(AudioLayerId id) {
        switch (id) {
            case AudioLayerId::Music:   return "MUS";
            case AudioLayerId::Ambient: return "AMB";
            case AudioLayerId::FxStem:  return "STM";
            case AudioLayerId::SfxBus:  return "SFX";
            default:                    return "BUS";
        }
    }
};

namespace ui_panels {

// Monochrome brutalist bass/peak energy visualizer bar
inline void draw_audio_meter(UiContext& ui, const PlaylistEngine& audio) {
    const auto& t = ui.theme;
    Rect r = ui.next_slot(24.0f);

    al_draw_filled_rectangle(r.x + t.shadow_offset, r.y + t.shadow_offset,
                             r.x + r.w + t.shadow_offset, r.y + r.h + t.shadow_offset, t.ink);
    al_draw_filled_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, t.bg);

    constexpr int num_bars = 16;
    float inner_w = r.w - t.padding * 2.0f;
    float bar_gap = 3.0f;
    float bar_w = (inner_w - bar_gap * (num_bars - 1)) / static_cast<float>(num_bars);

    for (int i = 0; i < num_bars; ++i) {
        float norm_idx = static_cast<float>(i) / static_cast<float>(num_bars - 1);
        float energy = (1.0f - norm_idx) * audio.smooth_bass + norm_idx * audio.smooth_peak;
        float shape = 0.65f + 0.35f * std::sin(norm_idx * 3.14159f);
        float fill_h = std::clamp(energy * shape, 0.08f, 1.0f) * (r.h - 8.0f);

        float bx = r.x + t.padding + i * (bar_w + bar_gap);
        float by_bottom = r.y + r.h - 4.0f;
        al_draw_filled_rectangle(bx, by_bottom - fill_h, bx + bar_w, by_bottom, t.ink);
    }

    al_draw_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, t.ink, t.border_width);
}

// Collapsible Audio Collection, Layer Mixer & Playlist Panel (docked bottom-left)
inline void draw_audio_panel(UiContext& ui, AudioPanelState& state,
                             PlaylistEngine& audio, AudioCollectionBank& bank,
                             LayeredAudioSystem& layers, AssetManager& assets,
                             ALLEGRO_DISPLAY* display) {
    const auto& t = ui.theme;
    const float panel_w = 320.0f;
    const float screen_h = static_cast<float>(al_get_display_height(display));

    const AudioCollection* active_col = bank.current();
    int total_tracks = active_col ? static_cast<int>(active_col->track_titles.size()) : 0;
    int visible_rows = std::min(total_tracks, AudioPanelState::max_visible_tracks);

    const float expanded_h = t.panel_header_height
                           + (24.0f + t.padding)                      // Visualizer meter
                           + (t.button_height + t.padding) * 3.0f     // Collection row + Layer mutes + Transport row
                           + (t.input_height + t.padding) * std::max(1, visible_rows)
                           + t.padding * 2.0f;

    float panel_h = state.open ? expanded_h : (t.panel_header_height + t.padding * 2.0f);
    float x = 16.0f;
    float y = screen_h - panel_h - 16.0f;

    ui.begin_box(LayoutDir::VBox, { x, y, panel_w, panel_h });

    // 1. Collapsible Header with Active Track Title
    std::string_view current_title = (active_col && audio.current_idx >= 0 &&
                                      audio.current_idx < static_cast<int>(active_col->track_titles.size()))
        ? std::string_view(active_col->track_titles[audio.current_idx])
        : std::string_view("NO TRACK");

    std::string header = state.open
        ? str_fmt("[-] AUDIO: %s", current_title.data())
        : str_fmt("[+] AUDIO: %s", current_title.data());

    if (ui.button(header, t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
    }

    if (state.open) {
        // 2. Real-time Bass / Peak Visualizer
        draw_audio_meter(ui, audio);

        // 3. Collection Switcher + Grouping Mode Row (HBox)
        Rect col_row = ui.next_slot(t.button_height);
        float col_btn_w = (col_row.w - t.gap) * 0.65f;
        float grp_btn_w = (col_row.w - t.gap) * 0.35f;

        ui.begin_box(LayoutDir::HBox, col_row, false);
        std::string col_label = active_col
            ? str_fmt("COL: %s [%zu/%zu]", active_col->name, bank.active_collection_idx + 1, bank.collections.size())
            : "COL: EMPTY";
        if (ui.button(col_label, col_btn_w, FontRole::Mono) && !bank.collections.empty()) {
            size_t next_col = (bank.active_collection_idx + 1) % bank.collections.size();
            bank.activate_index(next_col, audio, true);
            state.scroll_offset = 0;
        }

        // Grouping Mode Switcher (Folder vs By Type)
        const char* grp_label = (bank.grouping == CollectionGrouping::ByFolder) ? "FOLDER" : "BY TYPE";
        if (ui.button(grp_label, grp_btn_w, FontRole::Mono)) {
            bank.grouping = (bank.grouping == CollectionGrouping::ByFolder)
                ? CollectionGrouping::ByExtension
                : CollectionGrouping::ByFolder;
            bank.scan(assets);
            if (!bank.collections.empty()) bank.activate_index(0, audio, audio.is_playing);
            state.scroll_offset = 0;
        }
        ui.end_box();

        // 4. 4-Bus FX & Stem Layer Mute Controls (MUS | AMB | STM | SFX)
        Rect bus_row = ui.next_slot(t.button_height);
        constexpr size_t num_buses = static_cast<size_t>(AudioLayerId::COUNT);
        float bus_w = (bus_row.w - t.gap * (num_buses - 1)) / static_cast<float>(num_buses);

        ui.begin_box(LayoutDir::HBox, bus_row, false);
        for (size_t i = 0; i < num_buses; ++i) {
            auto id = static_cast<AudioLayerId>(i);
            bool muted = layers.buses[i].muted;
            std::string bus_lbl = str_fmt("%s:%s", AudioPanelState::layer_short_name(id).data(), muted ? "OFF" : "ON");
            if (ui.button(bus_lbl, bus_w, FontRole::Mono)) {
                layers.toggle_mute(id);
            }
        }
        ui.end_box();

        // 5. Transport Control Row (PREV | PLAY/PAUSE | NEXT | LOOP)
        Rect trans_row = ui.next_slot(t.button_height);
        float btn_w = (trans_row.w - t.gap * 3.0f) * 0.25f;

        ui.begin_box(LayoutDir::HBox, trans_row, false);
        if (ui.button("|<", btn_w)) audio.prev();
        if (ui.button(audio.is_playing ? "||" : ">", btn_w)) audio.toggle_play();
        if (ui.button(">|", btn_w)) audio.next();
        if (ui.button(audio.loop_playlist ? "LOOP" : "ONCE", btn_w, FontRole::Mono)) {
            audio.loop_playlist = !audio.loop_playlist;
        }
        ui.end_box();

        // 6. Active Collection Track List
        if (!active_col || total_tracks == 0) {
            ui.button("PUT TRACKS IN ASSETS/AUDIO/COLLECTIONS", t.input_height);
        } else {
            if (audio.current_idx < state.scroll_offset) {
                state.scroll_offset = audio.current_idx;
            } else if (audio.current_idx >= state.scroll_offset + AudioPanelState::max_visible_tracks) {
                state.scroll_offset = audio.current_idx - AudioPanelState::max_visible_tracks + 1;
            }

            for (int i = 0; i < visible_rows; ++i) {
                int idx = state.scroll_offset + i;
                bool is_active = (idx == audio.current_idx);
                std::string label = str_fmt("%02d. %s%s",
                    idx + 1,
                    active_col->track_titles[idx],
                    is_active ? "  [*]" : "");

                if (ui.button(label, t.input_height, FontRole::Mono)) {
                    audio.load_track(idx, true);
                }
            }
        }
    }

    ui.end_box();
}

} // namespace ui_panels
