#include "json.h"

#include <gtest/gtest.h>

#include <string>

TEST(Json, ParsesNestedDocumentAndExactIntegers) {
    const auto doc = json::parse(
        R"({"a": [1, 2.5, -3e2, true, false, null], "max": 18446744073709551615,)"
        R"( "neg": -9223372036854775808, "nested": {"k": "v"}})");
    EXPECT_EQ(doc.at("a").array().size(), 6u);
    EXPECT_DOUBLE_EQ(doc.at("a").array()[1].number(), 2.5);
    EXPECT_DOUBLE_EQ(doc.at("a").array()[2].number(), -300.0);
    EXPECT_TRUE(doc.at("a").array()[3].boolean());
    EXPECT_TRUE(doc.at("a").array()[5].is_null());
    // A double cannot hold these; the reader must not round them.
    EXPECT_EQ(doc.at("max").u64(), 18446744073709551615ull);
    EXPECT_EQ(doc.at("neg").i64(), INT64_MIN);
    EXPECT_EQ(doc.at("nested").at("k").string(), "v");
    EXPECT_EQ(doc.find("absent"), nullptr);
    EXPECT_THROW((void) doc.at("absent"), json::Error);
    EXPECT_THROW((void) doc.at("a").array()[1].u64(), json::Error);
    EXPECT_THROW((void) doc.at("nested").string(), json::Error);
}

TEST(Json, DecodesEscapesIncludingSurrogatePairs) {
    const auto doc = json::parse(
        R"(["\u00e7\u011f\u0131\u015f", "\ud83d\ude00", "tab\tq\"b\\s\/"])");
    EXPECT_EQ(doc.array()[0].string(), "\xC3\xA7\xC4\x9F\xC4\xB1\xC5\x9F");
    EXPECT_EQ(doc.array()[1].string(), "\xF0\x9F\x98\x80");
    EXPECT_EQ(doc.array()[2].string(), "tab\tq\"b\\s/");
}

TEST(Json, RejectsMalformedDocuments) {
    for (const char *bad : {"", "{", "[1,]", "{\"a\":1,}", "{\"a\" 1}", "01", "1.",
                            "-", "1e", "tru", "\"unterminated", "\"bad \\q\"",
                            "\"\\ud83d\"", "\"\\ude00\"", "\"\\u12\"", "{} x",
                            "{\"a\":1,\"a\":2}", "\"\x01\"", "\"\xC3\x28\""}) {
        EXPECT_THROW((void) json::parse(bad), json::Error) << bad;
    }
}

TEST(Json, DepthAndSizeLimitsFailCleanly) {
    // Deep nesting used to recurse without bound in the old readers.
    const std::string deep = std::string(100000, '[') + std::string(100000, ']');
    EXPECT_THROW((void) json::parse(deep), json::Error);
    EXPECT_NO_THROW((void) json::parse(std::string(60, '[') + std::string(60, ']')));
    EXPECT_THROW((void) json::parse("[1]", json::ParseLimits{.max_depth = 64, .max_bytes = 2}),
                 json::Error);
}

TEST(Json, QuoteRoundTripsAnyText) {
    const std::string text = std::string("a\"b\\c\n\r\t\b\f") + '\x01' + '\x1f' +
        "\xC5\x9Fifre \xF0\x9F\x98\x80";
    const std::string quoted = json::quote(text);
    EXPECT_EQ(quoted.find('\x01'), std::string::npos);
    EXPECT_EQ(json::parse(quoted).string(), text);
    EXPECT_EQ(json::quote(""), "\"\"");
}
