#include "core/application/messaging/ack_fragment_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/messaging_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(AckFragmentUseCaseTest, ForwardsFragmentIdentityAndFinalFileFlag)
{
    StrictMock<mock::AckFragment> remote;
    app::AckFragmentUseCase use_case {remote};
    const shd::SessionToken token {"test-session"};
    EXPECT_CALL(remote, ack_fragment(testing::Ref(token), _))
        .WillOnce([](const auto&, const ports::AckFragmentCommand& command)
        {
            EXPECT_EQ(command.chat, chat_id);
            EXPECT_EQ(command.sender, peer_id);
            EXPECT_EQ(command.message, message_id);
            EXPECT_EQ(command.chunk_index, 2U);
            EXPECT_TRUE(command.final_file_chunk);
            return ports::ServerResult<void>{failure()};
        });

    const auto result { use_case.execute(token, {chat_id, peer_id, message_id, 2, true}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::RemoteFailure);
}

} // namespace
} // namespace client::test
