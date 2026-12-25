#include "shared/session_token.hpp"

#include <gtest/gtest.h>

#include <sstream>

namespace
{

static_assert(!std::copyable<shd::SessionToken>);
static_assert(std::movable<shd::SessionToken>);

TEST(SessionTokenTest, SupportsExplicitAccessAndComparesValues)
{
    const std::string source { "session-test-token" };
    shd::SessionToken token { source };
    EXPECT_EQ(token.expose(), source);
    EXPECT_TRUE(token == shd::SessionToken{"session-test-token"});
    EXPECT_FALSE(token == shd::SessionToken{"other-token"});

    const shd::SessionToken moved { std::move(token) };
    EXPECT_EQ(moved.expose(), source);
}

TEST(SessionTokenTest, RedactsStreamAndFormatOutput)
{
    const shd::SessionToken token { "session-test-token" };
    std::ostringstream stream;
    stream << token;
    EXPECT_EQ(stream.str(), "[REDACTED]");
    EXPECT_EQ(std::format("token={}", token), "token=[REDACTED]");
}

} // namespace
