#include "core/support/fixtures.hpp"

#include <gtest/gtest.h>

namespace server::test
{
namespace
{

using domain::Friendship;
using domain::FriendshipError;

TEST(FriendshipTest, RejectsSelfRequestAndCreatesPendingRelationship)
{
    const auto self { Friendship::create(alice, alice) };
    ASSERT_FALSE(self);
    EXPECT_EQ(self.error(), FriendshipError::ReceiverIsSender);

    const auto request { Friendship::create(alice, bob) };
    ASSERT_TRUE(request);
    EXPECT_EQ(request->sender(), alice);
    EXPECT_EQ(request->receiver(), bob);
    EXPECT_EQ(request->status(), Friendship::Status::Pending);
    EXPECT_FALSE(request->id());
    EXPECT_FALSE(request->blocker());
}

TEST(FriendshipTest, OnlyRecipientMayRespondAndOnlyWhilePending)
{
    auto request { stored_friendship(Friendship::Status::Pending) };
    EXPECT_EQ(request.accept(alice), std::unexpected(FriendshipError::ReceiverIsNotRecipient));
    EXPECT_EQ(request.decline(outsider), std::unexpected(FriendshipError::ReceiverIsNotRecipient));
    EXPECT_EQ(request.status(), Friendship::Status::Pending);
    ASSERT_EQ(request.accept(bob), true);
    EXPECT_EQ(request.decline(bob), std::unexpected(FriendshipError::InvalidTransition));
    EXPECT_EQ(request.status(), Friendship::Status::Accepted);
}

TEST(FriendshipTest, OnlyBlockerMayUnblock)
{
    auto request { stored_friendship(Friendship::Status::Declined) };
    EXPECT_EQ(request.block(outsider), std::unexpected(FriendshipError::InvalidBlocker));
    ASSERT_EQ(request.block(alice), true);
    EXPECT_EQ(request.status(), Friendship::Status::Blocked);
    EXPECT_FALSE(request.unblock(bob));
    EXPECT_EQ(request.blocker(), alice);
    EXPECT_TRUE(request.unblock(alice));
    EXPECT_FALSE(request.blocker());
}

} // namespace
} // namespace server::test
