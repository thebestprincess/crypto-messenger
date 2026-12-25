#include "core/application/friendship/unblock_friend_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/friendship_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(UnblockFriendUseCaseTest, ForwardsRequestAndPreservesResult)
{
    StrictMock<mock::UnblockFriend> service;
    app::UnblockFriendUseCase use_case { service };
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(service, unblock_friend(testing::Ref(token), peer_id))
        .WillOnce(Return(ports::ServerResult<void>{}))
        .WillOnce(Return(failure()));

    const auto result { use_case.execute(token, peer_id) };
    ASSERT_TRUE(result);

    const auto rejected { use_case.execute(token, peer_id) };
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(rejected.error().remote_status, 13);
}

} // namespace
} // namespace client::test
