#include "core/application/friendship/accept_request_use_case.hpp"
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

class AcceptFriendshipRequestUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    NiceMock<MockLogger> logger;
    app::AcceptFriendshipRequestUseCase use_case { friendships, logger };
};

TEST_F(AcceptFriendshipRequestUseCaseTest, PersistsAcceptedRequest)
{
    using Status = domain::Friendship::Status;
    EXPECT_CALL(friendships, find_by_id(friendship_id))
        .WillOnce(Return(stored_friendship(Status::Pending)));
    EXPECT_CALL(friendships, save(_)).WillOnce([](const domain::Friendship& request)
    {
        EXPECT_EQ(request.status(), Status::Accepted);
        EXPECT_EQ(request.id(), friendship_id);
        return friendship_id;
    });

    EXPECT_TRUE(use_case.execute({bob, friendship_id}));
}

TEST_F(AcceptFriendshipRequestUseCaseTest, RejectsResponseFromSender)
{
    EXPECT_CALL(friendships, find_by_id(friendship_id))
        .WillOnce(Return(stored_friendship(domain::Friendship::Status::Pending)));

    EXPECT_EQ(use_case.execute({alice, friendship_id}),
              std::unexpected(domain::FriendError::FriendshipInvariantViolation));
}

} // namespace
} // namespace server::test
