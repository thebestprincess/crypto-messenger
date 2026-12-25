#include "core/application/friendship/remove_friend_use_case.hpp"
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

class RemoveFriendUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    StrictMock<MockUserRepository> users;
    NiceMock<MockLogger> logger;
    app::RemoveFriendUseCase use_case { friendships, users, logger };
};

TEST_F(RemoveFriendUseCaseTest, RemovesRelationshipByStoredId)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Accepted)));
    EXPECT_CALL(friendships, remove(friendship_id)).WillOnce(Return(true));

    EXPECT_TRUE(use_case.execute({alice, bob}));
}

TEST_F(RemoveFriendUseCaseTest, RejectsRemovalOfPendingRequest)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Pending)));

    EXPECT_EQ(use_case.execute({alice, bob}),
              std::unexpected(domain::FriendError::FriendshipInvariantViolation));
}

} // namespace
} // namespace server::test
