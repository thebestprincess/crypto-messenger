#include "core/application/friendship/get_pending_requests_use_case.hpp"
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

class GetPendingRequestsUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    NiceMock<MockLogger> logger;
    app::GetPendingRequestsUseCase use_case { friendships, logger };
};

TEST_F(GetPendingRequestsUseCaseTest, ReturnsRepositoryResultsForCaller)
{
    EXPECT_CALL(friendships, find_all_pending_for(alice))
        .WillOnce(Return(std::vector<ports::PendingRequestDto>{{friendship_id, bob, domain::Login::create("bobby").value()}}));

    const auto result { use_case.execute(alice) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->pending_req_list.size(), 1U);
    EXPECT_EQ(result->pending_req_list.front().friendship_id, friendship_id);
    EXPECT_EQ(result->pending_req_list.front().sender_id, bob);
    EXPECT_EQ(result->pending_req_list.front().sender_login.login(), "bobby");
}

TEST_F(GetPendingRequestsUseCaseTest, MapsRepositoryFailure)
{
    EXPECT_CALL(friendships, find_all_pending_for(alice))
        .WillOnce(Return(std::unexpected(domain::RepoError::DatabaseUnavailable)));

    EXPECT_EQ(use_case.execute(alice), std::unexpected(domain::FriendError::InternalError));
}

} // namespace
} // namespace server::test
