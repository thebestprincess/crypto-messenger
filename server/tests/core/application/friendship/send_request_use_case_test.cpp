#include "core/application/friendship/send_request_use_case.hpp"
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

class SendFriendshipRequestUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    StrictMock<MockUserRepository> users;
    NiceMock<MockLogger> logger;
    app::SendFriendshipRequestUseCase use_case { friendships, users, logger };
};

TEST_F(SendFriendshipRequestUseCaseTest, ReturnsIdOfRequestToExistingRecipient)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, create_or_reopen_pending(alice, bob)).WillOnce(Return(friendship_id));

    EXPECT_EQ(use_case.execute({alice, bob}), friendship_id);
}

TEST_F(SendFriendshipRequestUseCaseTest, RejectsRequestToSelfBeforeLookingUpRecipient)
{
    EXPECT_EQ(use_case.execute({alice, alice}),
              std::unexpected(domain::FriendError::FriendshipInvariantViolation));
}

TEST_F(SendFriendshipRequestUseCaseTest, RejectsUnknownRecipientWithoutCreatingRequest)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(Return(std::nullopt));

    EXPECT_EQ(use_case.execute({alice, bob}), std::unexpected(domain::FriendError::NotFound));
}

TEST_F(SendFriendshipRequestUseCaseTest, MapsDuplicateRequest)
{
    EXPECT_CALL(users, find_by_id(bob)).WillOnce(
        Return(stored_user(bob, domain::User::Status::Active)));
    EXPECT_CALL(friendships, create_or_reopen_pending(alice, bob)).WillOnce(
        Return(std::unexpected(domain::RepoError::AlreadyExists)));

    EXPECT_EQ(use_case.execute({alice, bob}), std::unexpected(domain::FriendError::AlreadyExists));
}

} // namespace
} // namespace server::test
