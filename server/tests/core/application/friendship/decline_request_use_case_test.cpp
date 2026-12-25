#include "core/application/friendship/decline_request_use_case.hpp"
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

class DeclineFriendshipRequestUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    NiceMock<MockLogger> logger;
    app::DeclineFriendshipRequestUseCase use_case { friendships, logger };
};

TEST_F(DeclineFriendshipRequestUseCaseTest, PersistsDeclinedRequest)
{
    using Status = domain::Friendship::Status;
    EXPECT_CALL(friendships, find_by_id(friendship_id))
        .WillOnce(Return(stored_friendship(Status::Pending)));
    EXPECT_CALL(friendships, save(_)).WillOnce([](const domain::Friendship& request)
    {
        EXPECT_EQ(request.status(), Status::Declined);
        EXPECT_EQ(request.id(), friendship_id);
        return friendship_id;
    });

    EXPECT_TRUE(use_case.execute({bob, friendship_id}));
}

TEST_F(DeclineFriendshipRequestUseCaseTest, RejectsDeclineAfterAcceptance)
{
    EXPECT_CALL(friendships, find_by_id(friendship_id))
        .WillOnce(Return(stored_friendship(domain::Friendship::Status::Accepted)));

    EXPECT_EQ(use_case.execute({bob, friendship_id}),
              std::unexpected(domain::FriendError::FriendshipInvariantViolation));
}

} // namespace
} // namespace server::test
