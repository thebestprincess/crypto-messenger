#include "core/application/chat/local_chat_sync.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/chat_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

class LocalChatSyncTest : public testing::Test
{
protected:
    StrictMock<mock::GetMyChats> remote;
    StrictMock<mock::LocalChatRepository> repository;
    app::LocalChatSync sync { remote, repository };
    const shd::SessionToken token {"test-session"};
};

TEST_F(LocalChatSyncTest, RejectsDuplicateRemoteChatBeforeWritingSnapshots)
{
    const ports::ChatSummary summary {chat_id, peer_id, "private", State::Active, {}};
    EXPECT_CALL(remote, get_my_chats(testing::Ref(token)))
        .WillOnce(Return(std::vector{summary, summary}));

    const auto result { sync.refresh(token) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::InvalidResponse);
}

TEST_F(LocalChatSyncTest, KeepsNewerLocalStateAndUnreadCount)
{
    const ports::ChatSummary summary {chat_id, peer_id, "private", State::Waiting_for_peer, {}};
    EXPECT_CALL(remote, get_my_chats(testing::Ref(token))).WillOnce(Return(std::vector{summary}));
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Active, 7)));

    const auto result { sync.refresh(token) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->size(), 1U);
    EXPECT_EQ(result->front().state, State::Active);
    EXPECT_EQ(result->front().unread_count, 7U);
}

TEST_F(LocalChatSyncTest, RetriesUpdateAgainstLatestSnapshotAfterConflict)
{
    using RepoError = ports::driven::LocalChatRepositoryError;
    testing::InSequence order;
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Active, 2)));
    EXPECT_CALL(repository, update(_, _)).WillOnce(Return(std::unexpected(RepoError::Conflict)));
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Active, 3)));
    EXPECT_CALL(repository, update(_, _)).WillOnce([](const auto& previous, const auto& updated)
    {
        EXPECT_EQ(previous.unread_count(), 3U);
        EXPECT_EQ(updated.unread_count(), 3U);
        EXPECT_EQ(updated.state(), State::Closed);
        return std::expected<void, RepoError>{};
    });

    const auto result { sync.update_state(token, chat_id, State::Closed) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, State::Closed);
}

} // namespace
} // namespace client::test
