#include "ui/ui.hpp"
#include "core/str_fmt.hpp"
#include <algorithm>

static bool hit(Rect r, float mx, float my) {
    return mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h;
}

static void draw_brutal_box(Rect r, const NeoTheme& t, ALLEGRO_COLOR fill) {
    al_draw_filled_rectangle(r.x + t.shadow_offset, r.y + t.shadow_offset,
                             r.x + r.w + t.shadow_offset, r.y + r.h + t.shadow_offset, t.ink);
    al_draw_filled_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, fill);
    al_draw_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, t.ink, t.border_width);
}

void UiContext::begin_box(LayoutDir dir, Rect r, bool draw_card) {
    if (draw_card) draw_brutal_box(r, theme, theme.bg);
    float start = (dir == LayoutDir::VBox) ? (r.y + theme.padding) : (r.x + theme.padding);
    stack.push_back({dir, r, start});
}

void UiContext::end_box() {
    if (!stack.empty()) stack.pop_back();
}

Rect UiContext::next_slot(float size) {
    auto& c = stack.back();
    Rect out{};
    if (c.dir == LayoutDir::VBox) {
        out = { c.bounds.x + theme.padding, c.cursor, c.bounds.w - theme.padding * 2.0f, size };
        c.cursor += size + theme.padding;
    } else {
        out = { c.cursor, c.bounds.y + theme.padding, size, c.bounds.h - theme.padding * 2.0f };
        c.cursor += size + theme.padding;
    }
    return out;
}

void UiContext::title_label(std::string_view text, float size) {
    float h = (size > 0.0f) ? size : theme.panel_header_height;
    Rect r = next_slot(h);

    al_draw_filled_rectangle(r.x + theme.shadow_offset, r.y + theme.shadow_offset,
                             r.x + r.w + theme.shadow_offset, r.y + r.h + theme.shadow_offset, theme.ink);
    al_draw_filled_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, theme.bg);

    ALLEGRO_FONT* f = theme.font(FontRole::Title);
    if (!f) f = font;
    if (f) {
        float text_y = r.y + (r.h - al_get_font_line_height(f)) * 0.5f;
        al_draw_text(f, theme.bg, r.x + theme.padding, text_y, 0, text.data());
    }
}

bool UiContext::button(std::string_view label, float size, FontRole role) {
    Rect r = next_slot(size);
    bool hovered = hit(r, mouse_x, mouse_y);
    draw_brutal_box(r, theme, hovered ? theme.accent : theme.bg);

    ALLEGRO_FONT* f = theme.font(role);
    if (!f) f = font;
    if (f) {
        float text_y = r.y + (r.h - al_get_font_line_height(f)) * 0.5f;
        al_draw_text(f, theme.ink, r.x + theme.padding, text_y, 0, label.data());
    }
    return hovered && mouse_clicked;
}

void UiContext::playlist_view(const std::vector<std::string>& tracks, int& current_idx, bool& is_playing) {
    if (button(is_playing ? "PAUSE AUDIO" : "PLAY AUDIO", theme.button_height)) {
        is_playing = !is_playing;
    }
    for (size_t i = 0; i < tracks.size(); ++i) {
        std::string lbl = str_fmt("%02d. %s%s", i + 1, tracks[i].c_str(), (i == current_idx) ? " [*]" : "");
        if (button(lbl, theme.input_height, FontRole::Mono)) {
            current_idx = static_cast<int>(i);
            is_playing = true;
        }
    }
}
