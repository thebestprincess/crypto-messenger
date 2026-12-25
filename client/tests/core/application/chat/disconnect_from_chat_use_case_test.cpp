#include "core/application/chat/disconnect_from_chat_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/chat_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(DisconnectFromChatUseCaseTest, ForwardsChatIdAndPreservesFailure)
{
    StrictMock<mock::DisconnectFromChat> remote;
    app::DisconnectFromChatUseCase use_case { remote };
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(remote, disconnect_from_chat(testing::Ref(token), chat_id))
        .WillOnce(Return(ports::ServerResult<void>{}))
        .WillOnce(Return(failure()));

    EXPECT_TRUE(use_case.execute(token, chat_id));
    const auto rejected { use_case.execute(token, chat_id) };
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(rejected.error().remote_status, 13);
}

} // namespace
} // namespace client::test
