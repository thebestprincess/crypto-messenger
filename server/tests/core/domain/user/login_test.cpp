#include "core/domain/user/login.hpp"

#include <gtest/gtest.h>

namespace server::domain
{
namespace
{

TEST(LoginTest, AcceptsBothLengthBoundariesAndPreservesCase)
{
    for (const auto& input : {std::string{"Ab_9"}, std::string(Login::max_length, 'A')})
    {
        const auto result { Login::create(input) };
        ASSERT_TRUE(result);
        EXPECT_EQ(result->login(), input);
    }
}

TEST(LoginTest, RejectsEmptyOutOfRangeAndUnsupportedCharacters)
{
    EXPECT_EQ(Login::create(""), std::unexpected(LoginError::IsEmpty));
    EXPECT_EQ(Login::create("abc"), std::unexpected(LoginError::InvalidSize));
    EXPECT_EQ(Login::create(std::string(Login::max_length + 1, 'a')),
              std::unexpected(LoginError::InvalidSize));
    for (const auto invalid : {"a bcd", "alice!", "josé"})
    {
        EXPECT_EQ(Login::create(invalid), std::unexpected(LoginError::InvalidChar));
    }
}

} // namespace
} // namespace server::domain
