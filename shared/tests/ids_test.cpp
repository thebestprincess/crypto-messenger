#include "shared/ids.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <unordered_set>

namespace
{

static_assert(!std::is_default_constructible_v<shd::UserId>);
static_assert(!std::is_constructible_v<shd::UserId, std::uint64_t>);
static_assert(!std::is_convertible_v<shd::UserId, shd::ChatId>);
static_assert(!std::is_convertible_v<shd::MessageId, shd::FriendshipId>);

template<typename Id>
class IdTest : public testing::Test {};

using Ids = testing::Types<shd::UserId, shd::ChatId, shd::MessageId, shd::FriendshipId>;
TYPED_TEST_SUITE(IdTest, Ids);

TYPED_TEST(IdTest, RejectsZero)
{
    const auto id { TypeParam::create(0) };
    ASSERT_FALSE(id);
    EXPECT_EQ(id.error(), shd::IdError::NonPositive);
}

TYPED_TEST(IdTest, AcceptsPositiveBoundaries)
{
    constexpr auto max { std::numeric_limits<typename TypeParam::value_type>::max() };
    const auto first { TypeParam::create(1) };
    const auto last { TypeParam::create(max) };

    ASSERT_TRUE(first);
    ASSERT_TRUE(last);
    EXPECT_EQ(first->value(), 1U);
    EXPECT_EQ(last->value(), max);
    EXPECT_LT(*first, *last);
}

TYPED_TEST(IdTest, WorksAsHashKeyAndFormatsUnderlyingValue)
{
    const auto id { TypeParam::create(42).value() };
    std::unordered_set<TypeParam> ids { id };
    EXPECT_TRUE(ids.contains(TypeParam::create(42).value()));
    EXPECT_FALSE(ids.contains(TypeParam::create(43).value()));
    EXPECT_EQ(std::format("{:04}", id), "0042");
}

} // namespace
