#pragma once
#include <cstdio>
#include <string>
#include <string_view>
#include <cstdarg>
#include <type_traits>

// Zero-dependency string formatting for platforms without <format> (e.g. AppleClang, Emscripten)
// Usage: str_fmt("SCORE: %05.0f", 123.456)

// Helper to convert any type to const char* for snprintf
inline const char* str_fmt_arg(const char* arg) {
    return arg;
}

template <typename T>
inline const char* str_fmt_arg(const T& arg) {
    if constexpr (std::is_same_v<std::decay_t<T>, std::string>) {
        return arg.c_str();
    } else if constexpr (std::is_same_v<std::decay_t<T>, std::string_view>) {
        return arg.data();
    } else {
        // For non-string types, snprintf will handle them
        return nullptr;
    }
}

template <typename... Args>
inline std::string str_fmt(const char* fmt, const Args&... args) {
    int len = std::snprintf(nullptr, 0, fmt, str_fmt_arg(args)...);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    std::snprintf(out.data(), out.size() + 1, fmt, str_fmt_arg(args)...);
    return out;
}

// Common format helpers
inline std::string str_fmt_int(int val) {
    return str_fmt("%d", val);
}

inline std::string str_fmt_float(float val, int precision = 0) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.*f", precision, val);
    return std::string(buf);
}

inline std::string str_fmt_time(float seconds, int precision = 1) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.*f", precision, seconds);
    return std::string(buf);
}
