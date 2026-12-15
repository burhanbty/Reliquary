#pragma once

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

// Small portability helpers that replace deprecated or warning-prone calls.

// UTF-8 text to a filesystem path. std::filesystem::u8path is deprecated
// since C++20; constructing from char8_t data is the replacement.
[[nodiscard]] inline std::filesystem::path path_from_utf8(const std::string_view text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

// Value of an environment variable, or nullopt when it is unset. Uses
// _dupenv_s on MSVC, where std::getenv is flagged as unsafe (C4996). Like
// getenv, the text is in the process code page, which Reliquary's manifest
// sets to UTF-8 on Windows.
[[nodiscard]] inline std::optional<std::string> environment_value(const char *name) {
#if defined(_MSC_VER)
    char *value = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&value, &length, name) != 0 || value == nullptr) return std::nullopt;
    std::string result(value);
    std::free(value);
    return result;
#else
    if (const char *value = std::getenv(name)) return std::string(value);
    return std::nullopt;
#endif
}
