#include "core/application/chat/close_chat_use_case.hpp"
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

class CloseChatUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::CloseChat> remote;
    StrictMock<mock::GetMyChats> list;
    StrictMock<mock::LocalChatRepository> repository;
    StrictMock<mock::ChatKeyExchange> keys;
    app::LocalChatSync sync { list, repository };
    app::CloseChatUseCase use_case { remote, sync, keys };
    const shd::SessionToken token {"test-session"};
};

TEST_F(CloseChatUseCaseTest, RemovesKeysAndPersistsClosureAfterRemoteSuccess)
{
    using RepoError = ports::driven::LocalChatRepositoryError;
    testing::InSequence order;
    EXPECT_CALL(remote, close_chat(testing::Ref(token), chat_id)).WillOnce(Return(ports::ServerResult<void>{}));
    EXPECT_CALL(keys, close(chat_id)).WillOnce(Return(ports::ServerResult<void>{}));
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Active)));
    EXPECT_CALL(repository, update(_, testing::Property(&domain::LocalChat::state, State::Closed)))
        .WillOnce(Return(std::expected<void, RepoError>{}));

    EXPECT_TRUE(use_case.execute(token, chat_id));
}

TEST_F(CloseChatUseCaseTest, RemoteFailureDoesNotEraseKeysOrChangeLocalState)
{
    EXPECT_CALL(remote, close_chat(testing::Ref(token), chat_id)).WillOnce(Return(failure()));

    const auto result { use_case.execute(token, chat_id) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::RemoteFailure);
}

} // namespace
} // namespace client::test
