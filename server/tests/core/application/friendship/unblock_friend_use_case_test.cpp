#include "core/application/friendship/unblock_friend_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/mocks.hpp"

namespace server::test
{
namespace
{

using testing::_;
using testing::NiceMock;
using testing::Return;
using testing::StrictMock;

class UnblockFriendUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    StrictMock<MockUserRepository> users;
    NiceMock<MockLogger> logger;
    app::UnblockFriendUseCase use_case { friendships, users, logger };
};

TEST_F(UnblockFriendUseCaseTest, RemovesRelationshipByStoredId)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Blocked, alice)));
    EXPECT_CALL(friendships, remove(friendship_id)).WillOnce(Return(true));

    EXPECT_TRUE(use_case.execute({alice, bob}));
}

TEST_F(UnblockFriendUseCaseTest, RejectsUnblockingByOtherParticipant)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Blocked, bob)));

    EXPECT_EQ(use_case.execute({alice, bob}),
              std::unexpected(domain::FriendError::FriendshipInvariantViolation));
}

} // namespace
} // namespace server::test
