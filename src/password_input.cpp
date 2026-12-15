#include "password_input.h"

#include <iostream>
#include <iterator>
#include <stdexcept>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace password_input {
namespace {

void require_non_empty(const std::string &password) {
    if (password.empty())
        throw std::invalid_argument("--password-stdin: the password is empty");
}

#if defined(_WIN32)
// Reads one line from the console as UTF-16 with echo disabled, so any
// Unicode password survives regardless of the console code page.
std::string read_console_without_echo(const HANDLE input) {
    DWORD original_mode = 0;
    GetConsoleMode(input, &original_mode);
    SetConsoleMode(input, (original_mode | ENABLE_LINE_INPUT) &
                              ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
    std::wstring wide;
    wchar_t buffer[256];
    bool line_complete = false;
    while (!line_complete) {
        DWORD read = 0;
        if (!ReadConsoleW(input, buffer, static_cast<DWORD>(std::size(buffer)),
                          &read, nullptr) || read == 0)
            break;
        for (DWORD i = 0; i < read; ++i) {
            if (buffer[i] == L'\r' || buffer[i] == L'\n') {
                line_complete = true;
                break;
            }
            wide.push_back(buffer[i]);
        }
    }
    SetConsoleMode(input, original_mode);
    std::cerr << '\n';
    SecureZeroMemory(buffer, sizeof(buffer));
    if (wide.empty()) return {};
    const int bytes = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), static_cast<int>(wide.size()),
        nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) {
        SecureZeroMemory(wide.data(), wide.size() * sizeof(wchar_t));
        throw std::invalid_argument("--password-stdin: the password is not valid text");
    }
    std::string utf8(static_cast<std::size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(),
                        static_cast<int>(wide.size()), utf8.data(), bytes,
                        nullptr, nullptr);
    SecureZeroMemory(wide.data(), wide.size() * sizeof(wchar_t));
    return utf8;
}
#endif

} // namespace

std::string read_password_line(std::istream &in) {
    std::string line;
    if (!std::getline(in, line))
        throw std::invalid_argument("--password-stdin: no password on standard input");
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);
    require_non_empty(line);
    return line;
}

std::string read_password_from_stdin(const char *prompt) {
#if defined(_WIN32)
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (input != INVALID_HANDLE_VALUE && input != nullptr &&
        GetConsoleMode(input, &mode)) {
        std::cerr << prompt << std::flush;
        std::string password = read_console_without_echo(input);
        require_non_empty(password);
        return password;
    }
#else
    if (isatty(STDIN_FILENO)) {
        std::cerr << prompt << std::flush;
        termios original{};
        const bool restore = tcgetattr(STDIN_FILENO, &original) == 0;
        if (restore) {
            termios silent = original;
            silent.c_lflag &= ~static_cast<tcflag_t>(ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &silent);
        }
        std::string password;
        std::getline(std::cin, password);
        if (restore) tcsetattr(STDIN_FILENO, TCSANOW, &original);
        std::cerr << '\n';
        require_non_empty(password);
        return password;
    }
#endif
    return read_password_line(std::cin);
}

} // namespace password_input
