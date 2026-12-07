// @tag: CORE // TEMPLATE
// @title: tpl::render
// @desc: Zero-regex, single-pass C++23 std::string_view token template renderer and file I/O helpers.
#pragma once

#include <string>
#include <string_view>
#include <span>
#include <utility>
#include <fstream>
#include <sstream>

namespace tpl {

using Token = std::pair<std::string_view, std::string_view>;

/// Replaces all `{{KEY}}` placeholders in `tmpl` with matching values from `tokens` in a single pass.
inline std::string render(std::string_view tmpl, std::span<const Token> tokens) {
    std::string out;
    out.reserve(tmpl.size() + 256);

    size_t pos = 0;
    while (pos < tmpl.size()) {
        size_t open = tmpl.find("{{", pos);
        if (open == std::string_view::npos) {
            out.append(tmpl.substr(pos));
            break;
        }
        out.append(tmpl.substr(pos, open - pos));

        size_t close = tmpl.find("}}", open + 2);
        if (close == std::string_view::npos) {
            out.append(tmpl.substr(open));
            break;
        }

        std::string_view key = tmpl.substr(open + 2, close - (open + 2));
        bool replaced = false;
        for (const auto& [k, val] : tokens) {
            if (k == key) {
                out.append(val);
                replaced = true;
                break;
            }
        }
        if (!replaced) {
            out.append(tmpl.substr(open, (close + 2) - open));
        }
        pos = close + 2;
    }
    return out;
}

/// Reads an entire text file into a `std::string` (returns empty string if missing).
inline std::string load_file(std::string_view path) {
    std::ifstream in{std::string(path)};
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

/// Writes `content` verbatim to `path` in binary mode.
inline bool save_file(std::string_view path, std::string_view content) {
    std::ofstream out{std::string(path), std::ios::binary};
    if (!out) return false;
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return true;
}

} // namespace tpl
