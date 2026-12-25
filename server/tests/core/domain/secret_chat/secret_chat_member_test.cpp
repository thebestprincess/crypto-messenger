#include "core/support/fixtures.hpp"

#include <gmock/gmock.h>

namespace server::test
{
namespace
{

TEST(SecretChatMemberTest, StartsWithoutKeyAndDoesNotReplaceSubmittedKey)
{
    using domain::SecretChatMember;
    auto member { SecretChatMember::create(alice, SecretChatMember::Role::Creator) };
    EXPECT_EQ(member.id(), alice);
    EXPECT_EQ(member.role(), SecretChatMember::Role::Creator);
    EXPECT_FALSE(member.public_key());
    ASSERT_TRUE(member.set_key(key(std::byte{1})));
    EXPECT_FALSE(member.set_key(key(std::byte{2})));
    ASSERT_TRUE(member.public_key());
    EXPECT_THAT(member.public_key()->key(), testing::ElementsAreArray(key_bytes(std::byte{1})));
}

} // namespace
} // namespace server::test
