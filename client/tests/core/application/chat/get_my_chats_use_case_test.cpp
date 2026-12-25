#include "core/application/chat/get_my_chats_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/chat_mocks.hpp"
#include "core/application/chat/local_chat_sync.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(GetMyChatsUseCaseTest, ReturnsSyncedChatsAndErasesKeysForClosedOnes)
{
    StrictMock<mock::GetMyChats> remote;
    StrictMock<mock::LocalChatRepository> repository;
    StrictMock<mock::ChatKeyExchange> keys;
    app::LocalChatSync sync {remote, repository};
    app::GetMyChatsUseCase use_case {sync, keys};
    const shd::SessionToken token {"test-session"};
    const ports::ChatSummary closed {chat_id, peer_id, "private", State::Closed, {}};
    EXPECT_CALL(remote, get_my_chats(testing::Ref(token))).WillOnce(Return(std::vector{closed}));
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Closed, 2)));
    EXPECT_CALL(keys, close(chat_id)).WillOnce(Return(ports::ServerResult<void>{}));

    const auto result { use_case.execute(token) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->size(), 1U);
    EXPECT_EQ(result->front().chat, chat_id);
    EXPECT_EQ(result->front().state, State::Closed);
    EXPECT_EQ(result->front().unread_count, 2U);
}

} // namespace
} // namespace client::test
