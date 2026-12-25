#include "core/application/friendship/get_pending_requests_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/friendship_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(GetPendingRequestsUseCaseTest, ForwardsRequestAndPreservesResult)
{
    StrictMock<mock::GetPendingRequests> service;
    app::GetPendingRequestsUseCase use_case { service };
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(service, get_pending_requests(testing::Ref(token)))
        .WillOnce(Return(std::vector<ports::PendingRequest>{{friendship_id, peer_id, "bobby"}}))
        .WillOnce(Return(failure()));

    const auto result { use_case.execute(token) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->size(), 1U);
    EXPECT_EQ(result->front().friendship_id, friendship_id);
    EXPECT_EQ(result->front().sender_id, peer_id);
    EXPECT_EQ(result->front().sender_login, "bobby");

    const auto rejected { use_case.execute(token) };
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(rejected.error().remote_status, 13);
}

} // namespace
} // namespace client::test
