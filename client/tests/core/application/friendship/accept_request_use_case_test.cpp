#include "core/application/friendship/accept_request_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/friendship_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(AcceptFriendshipRequestUseCaseTest, ForwardsRequestAndPreservesResult)
{
    StrictMock<mock::AcceptFriendshipRequest> service;
    app::AcceptFriendshipRequestUseCase use_case { service };
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(service, accept_request(testing::Ref(token), friendship_id))
        .WillOnce(Return(ports::ServerResult<void>{}))
        .WillOnce(Return(failure()));

    const auto result { use_case.execute(token, friendship_id) };
    ASSERT_TRUE(result);

    const auto rejected { use_case.execute(token, friendship_id) };
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(rejected.error().remote_status, 13);
}

} // namespace
} // namespace client::test
