#include "password_input.h"

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>

TEST(PasswordInput, ReadsFirstLineWithoutLineEnding) {
    std::istringstream crlf("secret\r\nsecond line\n");
    EXPECT_EQ(password_input::read_password_line(crlf), "secret");
    std::istringstream lf("with spaces inside \n");
    EXPECT_EQ(password_input::read_password_line(lf), "with spaces inside ");
    std::istringstream no_newline("last");
    EXPECT_EQ(password_input::read_password_line(no_newline), "last");
}

TEST(PasswordInput, StripsUtf8ByteOrderMarkAndKeepsUtf8Text) {
    std::istringstream bom("\xEF\xBB\xBFg\xC3\xBCvenli\n");
    EXPECT_EQ(password_input::read_password_line(bom), "g\xC3\xBCvenli");
}

TEST(PasswordInput, RejectsMissingOrEmptyPassword) {
    std::istringstream nothing("");
    EXPECT_THROW((void) password_input::read_password_line(nothing),
                 std::invalid_argument);
    std::istringstream empty_line("\r\n");
    EXPECT_THROW((void) password_input::read_password_line(empty_line),
                 std::invalid_argument);
    std::istringstream bom_only("\xEF\xBB\xBF\n");
    EXPECT_THROW((void) password_input::read_password_line(bom_only),
                 std::invalid_argument);
}
