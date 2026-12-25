#include "shared/dh_public_key.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace
{

using Key = shd::DhPublicKey;

TEST(DhPublicKeyTest, BothFactoriesRejectLengthsOutsideTheDomain)
{
    for (const auto length : {0UZ, Key::key_size - 1, Key::key_size + 1})
    {
        const Key::key_t bytes(length);
        const auto owned { Key::create(bytes) };
        const auto viewed { Key::create(Key::key_view{bytes}) };
        ASSERT_FALSE(owned);
        ASSERT_FALSE(viewed);
        EXPECT_EQ(owned.error(), shd::DhPublicKeyError::InvalidLength);
        EXPECT_EQ(viewed.error(), shd::DhPublicKeyError::InvalidLength);
    }
}

TEST(DhPublicKeyTest, BothFactoriesPreserveExactlyOneKeyAndOwnTheBytes)
{
    Key::key_t bytes(Key::key_size);
    bytes.front() = std::byte{1};
    bytes.back() = std::byte{42};
    const auto owned { Key::create(bytes) };
    const auto viewed { Key::create(Key::key_view{bytes}) };
    ASSERT_TRUE(owned);
    ASSERT_TRUE(viewed);
    EXPECT_TRUE(std::ranges::equal(owned->key(), bytes));
    EXPECT_TRUE(std::ranges::equal(viewed->key(), bytes));

    bytes.front() = std::byte{2};
    EXPECT_EQ(viewed->key().front(), std::byte{1});
}

} // namespace
