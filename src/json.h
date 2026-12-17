#pragma once

// Strict JSON reader and string escaper shared by every file format that
// Reliquary reads back: Video Set manifests, Test Lab manifests, recovery and
// sync state. It replaces several hand-written "find the key" readers that
// matched keys anywhere in the text, could not decode \uXXXX escapes and had
// no depth limit.
//
// * Numbers keep their source text, so 64-bit integers are exact (a double
//   loses precision above 2^53).
// * \uXXXX escapes, including surrogate pairs, decode to UTF-8; unpaired
//   surrogates and invalid UTF-8 are rejected.
// * Nesting depth and duplicate keys are checked; trailing data is an error.
// Every problem throws json::Error (a std::runtime_error).

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace json {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Value;
using Object = std::map<std::string, Value, std::less<>>;
using Array = std::vector<Value>;

struct Number {
    std::string text;  // exactly as written in the document
};

class Value {
public:
    using Storage = std::variant<std::nullptr_t, bool, Number, std::string, Object, Array>;

    Value() = default;
    explicit Value(Storage storage) : storage_(std::move(storage)) {}

    [[nodiscard]] bool is_null() const { return std::holds_alternative<std::nullptr_t>(storage_); }
    [[nodiscard]] bool is_bool() const { return std::holds_alternative<bool>(storage_); }
    [[nodiscard]] bool is_number() const { return std::holds_alternative<Number>(storage_); }
    [[nodiscard]] bool is_string() const { return std::holds_alternative<std::string>(storage_); }
    [[nodiscard]] bool is_object() const { return std::holds_alternative<Object>(storage_); }
    [[nodiscard]] bool is_array() const { return std::holds_alternative<Array>(storage_); }

    [[nodiscard]] const Object &object() const;
    [[nodiscard]] const Array &array() const;
    [[nodiscard]] const std::string &string() const;
    [[nodiscard]] bool boolean() const;
    // Finite number; integers and decimals.
    [[nodiscard]] double number() const;
    // Integers, exact in 64 bits. A decimal with an integral value ("30.0",
    // "1e3") is accepted up to 2^53, as older writers produced such text.
    [[nodiscard]] uint64_t u64() const;
    [[nodiscard]] int64_t i64() const;
    [[nodiscard]] int integer() const;

    // Object member access. at() throws "missing JSON field: <key>".
    [[nodiscard]] const Value &at(std::string_view key) const;
    [[nodiscard]] const Value *find(std::string_view key) const;

    [[nodiscard]] const Storage &storage() const { return storage_; }

private:
    Storage storage_ = nullptr;
};

struct ParseLimits {
    std::size_t max_depth = 64;
    std::size_t max_bytes = 64u * 1024u * 1024u;
};

[[nodiscard]] Value parse(std::string_view text, ParseLimits limits = {});

// `text` as a quoted JSON string literal. Control characters use \uXXXX;
// other bytes, UTF-8 included, are copied unchanged.
[[nodiscard]] std::string quote(std::string_view text);

} // namespace json
