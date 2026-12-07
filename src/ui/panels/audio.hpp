// @tag: UI PANEL // AUDIO
// @title: ui_panels::draw_audio_panel
// @desc: Collapsible audio collection switcher, 4-bus stem mixer, transport & track list.
#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <string>
#include <string_view>
#include <algorithm>
#include <cmath>

#include "ui/ui.hpp"
#include "ui/elements/button.hpp"
#include "ui/elements/list.hpp"
#include "audio/playlist.hpp"
#include "audio/collections.hpp"
#include "audio/layers.hpp"
#include "core/assets.hpp"
#include "core/str_fmt.hpp"

/// Persistent UI state for the bottom-left Audio Collection & Mixer panel.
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

/// Renders a 16-bar monochrome bass/peak energy visualizer slot inside the active layout container.
inline void draw_audio_meter(ui::State& ui, const PlaylistEngine& audio) {
    const auto& t = ui.theme;
    ui::Rect r = ui::next_slot(ui, 24.0f);
    ui::draw_brutal_card(t, r, t.bg, true);

    constexpr int num_bars = 16;
    float inner_w = r.w - t.padding * 2.0f;
    float bar_gap = 3.0f;
    float bar_w   = (inner_w - bar_gap * (num_bars - 1)) / static_cast<float>(num_bars);

    for (int i = 0; i < num_bars; ++i) {
        float norm_idx  = static_cast<float>(i) / static_cast<float>(num_bars - 1);
        float energy    = (1.0f - norm_idx) * audio.smooth_bass + norm_idx * audio.smooth_peak;
        float shape     = 0.65f + 0.35f * std::sin(norm_idx * 3.14159f);
        float fill_h    = std::clamp(energy * shape, 0.08f, 1.0f) * (r.h - 8.0f);
        float bx        = r.x + t.padding + i * (bar_w + bar_gap);
        float by_bottom = r.y + r.h - 4.0f;
        al_draw_filled_rectangle(bx, by_bottom - fill_h, bx + bar_w, by_bottom, t.ink);
    }
}

/// Draws the collapsible bottom-left Audio Collection, 4-Bus Mixer & Track List panel.
inline void draw_audio_panel(ui::State& ui, AudioPanelState& state,
                             PlaylistEngine& audio, AudioCollectionBank& bank,
                             LayeredAudioSystem& layers, AssetManager& assets,
                             ALLEGRO_DISPLAY* display) {
    const auto& t = ui.theme;
    const float panel_w  = 320.0f;
    const float screen_h = static_cast<float>(al_get_display_height(display));

    const AudioCollection* active_col = bank.current();
    int total_tracks = active_col ? static_cast<int>(active_col->track_titles.size()) : 0;
    int visible_rows = std::min(total_tracks, AudioPanelState::max_visible_tracks);

    const float expanded_h = t.panel_header_height
                           + (24.0f + t.padding)
                           + (t.button_height + t.padding) * 3.0f
                           + (t.input_height + t.padding) * std::max(1, visible_rows)
                           + t.padding * 2.0f;

    float panel_h = state.open ? expanded_h : (t.panel_header_height + t.padding * 2.0f);
    ui::begin_box(ui, ui::LayoutDir::VBox, { 16.0f, screen_h - panel_h - 16.0f, panel_w, panel_h });

    std::string_view current_title = (active_col && audio.current_idx >= 0 &&
                                      audio.current_idx < static_cast<int>(active_col->track_titles.size()))
        ? std::string_view(active_col->track_titles[audio.current_idx])
        : std::string_view("NO TRACK");

    std::string header = state.open
        ? str_fmt("[-] AUDIO: %.*s", static_cast<int>(current_title.size()), current_title.data())
        : str_fmt("[+] AUDIO: %.*s", static_cast<int>(current_title.size()), current_title.data());

    if (ui::button(ui, header, t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
    }

    if (state.open) {
        draw_audio_meter(ui, audio);

        // Collection Switcher + Grouping Mode Row
        ui::Rect col_row = ui::next_slot(ui, t.button_height);
        float col_btn_w  = (col_row.w - t.gap) * 0.65f;
        float grp_btn_w  = (col_row.w - t.gap) * 0.35f;

        ui::begin_box(ui, ui::LayoutDir::HBox, col_row, false);
        std::string col_label = active_col
            ? str_fmt("COL: %s [%zu/%zu]", active_col->name.c_str(), bank.active_collection_idx + 1, bank.collections.size())
            : "COL: EMPTY";
        if (ui::button(ui, col_label, col_btn_w, FontRole::Mono) && !bank.collections.empty()) {
            bank.activate_index((bank.active_collection_idx + 1) % bank.collections.size(), audio, true);
            state.scroll_offset = 0;
        }

        const char* grp_label = (bank.grouping == CollectionGrouping::ByFolder) ? "FOLDER" : "BY TYPE";
        if (ui::button(ui, grp_label, grp_btn_w, FontRole::Mono)) {
            bank.grouping = (bank.grouping == CollectionGrouping::ByFolder)
                ? CollectionGrouping::ByExtension
                : CollectionGrouping::ByFolder;
            bank.scan(assets);
            if (!bank.collections.empty()) bank.activate_index(0, audio, audio.is_playing);
            state.scroll_offset = 0;
        }
        ui::end_box(ui);

        // 4-Bus FX & Stem Layer Mute Controls
        ui::Rect bus_row = ui::next_slot(ui, t.button_height);
        constexpr size_t num_buses = static_cast<size_t>(AudioLayerId::COUNT);
        float bus_w = (bus_row.w - t.gap * (num_buses - 1)) / static_cast<float>(num_buses);

        ui::begin_box(ui, ui::LayoutDir::HBox, bus_row, false);
        for (size_t i = 0; i < num_buses; ++i) {
            auto id    = static_cast<AudioLayerId>(i);
            bool muted = layers.buses[i].muted;
            auto short_name = AudioPanelState::layer_short_name(id);
            std::string bus_lbl = str_fmt("%.*s:%s", static_cast<int>(short_name.size()), short_name.data(), muted ? "OFF" : "ON");
            if (ui::button(ui, bus_lbl, bus_w, FontRole::Mono)) {
                layers.set_muted(id, !muted);
            }
        }
        ui::end_box(ui);

        // Transport Controls Row
        ui::Rect tr_row = ui::next_slot(ui, t.button_height);
        float tr_w = (tr_row.w - t.gap * 2.0f) / 3.0f;
        ui::begin_box(ui, ui::LayoutDir::HBox, tr_row, false);
        if (ui::button(ui, "|< PREV", tr_w, FontRole::Mono)) audio.prev();
        if (ui::button(ui, audio.is_playing ? "|| PAUSE" : "> PLAY", tr_w, FontRole::Mono)) audio.toggle_play_pause();
        if (ui::button(ui, "NEXT >|", tr_w, FontRole::Mono)) audio.next();
        ui::end_box(ui);

        // Generic Selectable Track List
        if (active_col) {
            if (auto selected_idx = ui::selectable_list(ui, active_col->track_titles, audio.current_idx,
                                                       state.scroll_offset, AudioPanelState::max_visible_tracks, t.input_height)) {
                audio.load_track(*selected_idx);
            }
        } else {
            ui::button(ui, "(NO TRACKS FOUND)", t.input_height, FontRole::Mono, false);
        }
    }

    ui::end_box(ui);
}

} // namespace ui_panels
