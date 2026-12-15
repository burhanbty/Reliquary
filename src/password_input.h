#pragma once

#include <istream>
#include <string>

// Passwords given as "--password <pwd>" are visible to other processes in
// the command line and can land in shell history. --password-stdin reads the
// password from standard input instead: from a pipe or file as its first
// line, or interactively from a console without echoing it.

namespace password_input {

// First line of `in`, without a trailing CR and without a leading UTF-8 byte
// order mark (PowerShell may add one to piped text). Throws
// std::invalid_argument when there is no line or the password is empty.
[[nodiscard]] std::string read_password_line(std::istream &in);

// Reads the password for --password-stdin. When standard input is an
// interactive console, `prompt` is written to standard error and the typed
// characters are not echoed; otherwise the first line of standard input is
// used. Console input is returned as UTF-8.
[[nodiscard]] std::string read_password_from_stdin(const char *prompt);

} // namespace password_input
