#include "core/domain/user/password_hash.hpp"

#include <gtest/gtest.h>

namespace server::domain
{
namespace
{

TEST(PasswordHashTest, PreservesPrintableAsciiIncludingBoundaries)
{
    const auto hash { PasswordHash::restore("!$encoded$hash~") };
    ASSERT_TRUE(hash);
    EXPECT_EQ(hash->hash_sv(), "!$encoded$hash~");
    EXPECT_EQ(hash->hash_str(), hash->hash_sv());
}

TEST(PasswordHashTest, RejectsEmptyWhitespaceAndControlBytes)
{
    const auto empty { PasswordHash::restore("") };
    ASSERT_FALSE(empty);
    EXPECT_EQ(empty.error(), PasswordHashError::Empty);

    for (const auto invalid : {"a b", "a\tb", "a\x7f", "a\xff"})
    {
        const auto result { PasswordHash::restore(invalid) };
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error(), PasswordHashError::InvalidChar);
    }
}

} // namespace
} // namespace server::domain
