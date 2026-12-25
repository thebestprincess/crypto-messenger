#include "core/application/friendship/send_request_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/friendship_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(SendFriendshipRequestUseCaseTest, ForwardsRequestAndPreservesResult)
{
    StrictMock<mock::SendFriendshipRequest> service;
    app::SendFriendshipRequestUseCase use_case { service };
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(service, send_request(testing::Ref(token), peer_id))
        .WillOnce(Return(friendship_id))
        .WillOnce(Return(failure()));

    const auto result { use_case.execute(token, peer_id) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, friendship_id);

    const auto rejected { use_case.execute(token, peer_id) };
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(rejected.error().remote_status, 13);
}

} // namespace
} // namespace client::test
