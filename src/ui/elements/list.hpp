// @tag: UI ELEMENT // LIST
// @title: ui::selectable_list
// @desc: Generic data-driven scrollable list returning the clicked item index as std::optional<int>.
#pragma once

#include <string>
#include <span>
#include <optional>
#include <algorithm>
#include "ui/elements/button.hpp"
#include "core/str_fmt.hpp"

namespace ui {

/// Renders a scrollable window of selectable rows from any `std::span<const std::string>`.
/// @return Index of the clicked row (`0 .. items.size() - 1`), or `std::nullopt` if none was clicked.
inline std::optional<int> selectable_list(State& s, std::span<const std::string> items,
                                          int selected_idx, int scroll_offset = 0,
                                          int max_rows = 5, float row_h = 28.0f) {
    if (items.empty()) {
        button(s, "(EMPTY)", row_h, FontRole::Mono, false);
        return std::nullopt;
    }

    int total = static_cast<int>(items.size());
    int count = std::min(total, max_rows);
    int start = std::clamp(scroll_offset, 0, std::max(0, total - count));

    std::optional<int> clicked_idx;
    for (int row = 0; row < count; ++row) {
        int idx = start + row;
        bool active = (idx == selected_idx);
        std::string lbl = str_fmt("%02d. %s%s", idx + 1, items[idx].c_str(), active ? " [*]" : "");
        if (button(s, lbl, row_h, FontRole::Mono)) {
            clicked_idx = idx;
        }
    }
    return clicked_idx;
}

} // namespace ui
