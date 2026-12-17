#include "json.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace json {
namespace {

bool valid_utf8(const std::string_view text) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto c = static_cast<unsigned char>(text[i]);
        std::size_t length = 0;
        uint32_t code = 0;
        if (c < 0x80) { ++i; continue; }
        if ((c & 0xE0) == 0xC0) { length = 2; code = c & 0x1F; }
        else if ((c & 0xF0) == 0xE0) { length = 3; code = c & 0x0F; }
        else if ((c & 0xF8) == 0xF0) { length = 4; code = c & 0x07; }
        else return false;
        if (i + length > text.size()) return false;
        for (std::size_t k = 1; k < length; ++k) {
            const auto next = static_cast<unsigned char>(text[i + k]);
            if ((next & 0xC0) != 0x80) return false;
            code = (code << 6) | (next & 0x3F);
        }
        if ((length == 2 && code < 0x80) || (length == 3 && code < 0x800) ||
            (length == 4 && (code < 0x10000 || code > 0x10FFFF)) ||
            (code >= 0xD800 && code <= 0xDFFF))
            return false;
        i += length;
    }
    return true;
}

void append_utf8(std::string &out, const uint32_t code) {
    if (code <= 0x7F) {
        out.push_back(static_cast<char>(code));
    } else if (code <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (code >> 6)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    } else if (code <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (code >> 12)));
        out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (code >> 18)));
        out.push_back(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    }
}

class Parser {
public:
    Parser(const std::string_view text, const ParseLimits limits)
        : text_(text), limits_(limits) {}

    Value document() {
        if (text_.size() > limits_.max_bytes) fail("document is too large");
        // A UTF-8 byte order mark is tolerated, as some editors add one.
        if (text_.substr(0, 3) == "\xEF\xBB\xBF") pos_ = 3;
        Value result = value(0);
        skip();
        if (pos_ != text_.size()) fail("unexpected trailing data");
        return result;
    }

private:
    std::string_view text_;
    ParseLimits limits_;
    std::size_t pos_ = 0;

    [[noreturn]] void fail(const std::string &message) const {
        throw Error("invalid JSON at byte " + std::to_string(pos_) + ": " + message);
    }
    void skip() {
        while (pos_ < text_.size() &&
               (text_[pos_] == ' ' || text_[pos_] == '\t' ||
                text_[pos_] == '\n' || text_[pos_] == '\r'))
            ++pos_;
    }
    bool consume(const char c) {
        skip();
        if (pos_ < text_.size() && text_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    Value value(const std::size_t depth) {
        if (depth > limits_.max_depth) fail("nesting is too deep");
        skip();
        if (pos_ >= text_.size()) fail("unexpected end of input");
        switch (text_[pos_]) {
            case '{': return object(depth);
            case '[': return array(depth);
            case '"': return Value(string());
            case 't': literal("true"); return Value(true);
            case 'f': literal("false"); return Value(false);
            case 'n': literal("null"); return Value(nullptr);
            default: return Value(number());
        }
    }
    void literal(const std::string_view expected) {
        if (text_.substr(pos_, expected.size()) != expected) fail("invalid literal");
        pos_ += expected.size();
    }
    Value object(const std::size_t depth) {
        ++pos_;  // '{'
        Object out;
        if (consume('}')) return Value(std::move(out));
        while (true) {
            skip();
            if (pos_ >= text_.size() || text_[pos_] != '"') fail("expected an object key");
            std::string key = string();
            if (!consume(':')) fail("expected ':'");
            Value member = value(depth + 1);
            if (!out.emplace(std::move(key), std::move(member)).second)
                fail("duplicate object key");
            if (consume('}')) break;
            if (!consume(',')) fail("expected ',' or '}'");
        }
        return Value(std::move(out));
    }
    Value array(const std::size_t depth) {
        ++pos_;  // '['
        Array out;
        if (consume(']')) return Value(std::move(out));
        while (true) {
            out.push_back(value(depth + 1));
            if (consume(']')) break;
            if (!consume(',')) fail("expected ',' or ']'");
        }
        return Value(std::move(out));
    }
    uint32_t hex4() {
        if (pos_ + 4 > text_.size()) fail("short unicode escape");
        uint32_t code = 0;
        for (int i = 0; i < 4; ++i) {
            const char h = text_[pos_++];
            code <<= 4;
            if (h >= '0' && h <= '9') code |= static_cast<uint32_t>(h - '0');
            else if (h >= 'a' && h <= 'f') code |= static_cast<uint32_t>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') code |= static_cast<uint32_t>(h - 'A' + 10);
            else fail("invalid unicode escape");
        }
        return code;
    }
    std::string string() {
        ++pos_;  // '"'
        std::string out;
        while (true) {
            if (pos_ >= text_.size()) fail("unterminated string");
            const char c = text_[pos_++];
            if (c == '"') break;
            if (static_cast<unsigned char>(c) < 0x20) fail("control character in string");
            if (c != '\\') { out.push_back(c); continue; }
            if (pos_ >= text_.size()) fail("unterminated escape");
            switch (const char escaped = text_[pos_++]) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    uint32_t code = hex4();
                    if (code >= 0xD800 && code <= 0xDBFF) {
                        if (text_.substr(pos_, 2) != "\\u") fail("unpaired surrogate");
                        pos_ += 2;
                        const uint32_t low = hex4();
                        if (low < 0xDC00 || low > 0xDFFF) fail("unpaired surrogate");
                        code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                    } else if (code >= 0xDC00 && code <= 0xDFFF) {
                        fail("unpaired surrogate");
                    }
                    append_utf8(out, code);
                    break;
                }
                default:
                    (void) escaped;
                    fail("invalid escape");
            }
        }
        if (!valid_utf8(out)) fail("string is not valid UTF-8");
        return out;
    }
    Number number() {
        const std::size_t start = pos_;
        if (pos_ < text_.size() && text_[pos_] == '-') ++pos_;
        const auto digits = [&] {
            const std::size_t from = pos_;
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
            return pos_ - from;
        };
        const std::size_t integer_start = pos_;
        if (digits() == 0) fail("invalid value");
        if (text_[integer_start] == '0' && pos_ - integer_start > 1) fail("leading zero");
        if (pos_ < text_.size() && text_[pos_] == '.') {
            ++pos_;
            if (digits() == 0) fail("invalid number");
        }
        if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) ++pos_;
            if (digits() == 0) fail("invalid number");
        }
        return Number{std::string(text_.substr(start, pos_ - start))};
    }
};

[[noreturn]] void type_error(const char *expected) {
    throw Error(std::string("expected a JSON ") + expected);
}

} // namespace

const Object &Value::object() const {
    if (const auto *value = std::get_if<Object>(&storage_)) return *value;
    type_error("object");
}

const Array &Value::array() const {
    if (const auto *value = std::get_if<Array>(&storage_)) return *value;
    type_error("array");
}

const std::string &Value::string() const {
    if (const auto *value = std::get_if<std::string>(&storage_)) return *value;
    type_error("string");
}

bool Value::boolean() const {
    if (const auto *value = std::get_if<bool>(&storage_)) return *value;
    type_error("boolean");
}

double Value::number() const {
    const auto *value = std::get_if<Number>(&storage_);
    if (!value) type_error("number");
    const double result = std::strtod(value->text.c_str(), nullptr);
    if (!std::isfinite(result)) throw Error("JSON number is out of range");
    return result;
}

uint64_t Value::u64() const {
    const auto *value = std::get_if<Number>(&storage_);
    if (!value) type_error("number");
    uint64_t result = 0;
    const auto *begin = value->text.data();
    const auto *end = begin + value->text.size();
    const auto parsed = std::from_chars(begin, end, result);
    if (parsed.ec == std::errc{} && parsed.ptr == end) return result;
    const double approximate = number();
    if (approximate >= 0.0 && approximate <= 9007199254740992.0 &&
        std::floor(approximate) == approximate)
        return static_cast<uint64_t>(approximate);
    throw Error("expected a non-negative 64-bit JSON integer");
}

int64_t Value::i64() const {
    const auto *value = std::get_if<Number>(&storage_);
    if (!value) type_error("number");
    int64_t result = 0;
    const auto *begin = value->text.data();
    const auto *end = begin + value->text.size();
    const auto parsed = std::from_chars(begin, end, result);
    if (parsed.ec == std::errc{} && parsed.ptr == end) return result;
    const double approximate = number();
    if (approximate >= -9007199254740992.0 && approximate <= 9007199254740992.0 &&
        std::floor(approximate) == approximate)
        return static_cast<int64_t>(approximate);
    throw Error("expected a 64-bit JSON integer");
}

int Value::integer() const {
    const int64_t value = i64();
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw Error("JSON integer does not fit in an int");
    return static_cast<int>(value);
}

const Value *Value::find(const std::string_view key) const {
    const auto &members = object();
    const auto it = members.find(key);
    return it == members.end() ? nullptr : &it->second;
}

const Value &Value::at(const std::string_view key) const {
    if (const auto *member = find(key)) return *member;
    throw Error("missing JSON field: " + std::string(key));
}

Value parse(const std::string_view text, const ParseLimits limits) {
    return Parser(text, limits).document();
}

std::string quote(const std::string_view text) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(text.size() + 2);
    out.push_back('"');
    for (const char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    out += "\\u00";
                    out.push_back(hex[(static_cast<unsigned char>(c) >> 4) & 0xF]);
                    out.push_back(hex[static_cast<unsigned char>(c) & 0xF]);
                } else {
                    out.push_back(c);
                }
        }
    }
    out.push_back('"');
    return out;
}

} // namespace json
