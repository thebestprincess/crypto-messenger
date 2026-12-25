#include "core/application/chat/connect_to_chat_use_case.hpp"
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

class ConnectToChatUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::ConnectToChat> remote;
    StrictMock<mock::GetMyChats> list;
    StrictMock<mock::LocalChatRepository> repository;
    StrictMock<mock::ChatKeyExchange> keys;
    app::LocalChatSync sync { list, repository };
    app::ConnectToChatUseCase use_case { remote, sync, keys };
    const shd::SessionToken token {"test-session"};
};

TEST_F(ConnectToChatUseCaseTest, SavesActiveStateBeforeCompletingKeyExchange)
{
    using RepoError = ports::driven::LocalChatRepositoryError;
    testing::InSequence order;
    EXPECT_CALL(keys, prepare(chat_id)).WillOnce(Return(public_key()));
    EXPECT_CALL(remote, connect_to_chat(testing::Ref(token), _))
        .WillOnce([](const auto&, const ports::ConnectToChatCommand& command)
        {
            const auto sent { public_key() };
            EXPECT_EQ(command.chat, chat_id);
            EXPECT_THAT(command.dh_public_key.key(), testing::ElementsAreArray(sent.key()));
            return ports::ChatConnection{State::Active, public_key(std::byte{3})};
        });
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Created)));
    EXPECT_CALL(repository, update(_, testing::Property(&domain::LocalChat::state, State::Active)))
        .WillOnce(Return(std::expected<void, RepoError>{}));
    EXPECT_CALL(keys, complete(chat_id, _)).WillOnce([](shd::ChatId, const shd::DhPublicKey& key)
    {
        const auto expected { public_key(std::byte{3}) };
        EXPECT_THAT(key.key(), testing::ElementsAreArray(expected.key()));
        return true;
    });
    EXPECT_CALL(keys, has_key(chat_id)).WillOnce(Return(true));

    const auto result { use_case.execute(token, chat_id) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->state, State::Active);
    EXPECT_TRUE(result->key_ready);
}

TEST_F(ConnectToChatUseCaseTest, RejectsActiveResponseWithoutPeerKey)
{
    EXPECT_CALL(keys, prepare(chat_id)).WillOnce(Return(public_key()));
    EXPECT_CALL(remote, connect_to_chat(testing::Ref(token), _))
        .WillOnce(Return(ports::ChatConnection{State::Active, std::nullopt}));

    const auto result { use_case.execute(token, chat_id) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::InvalidResponse);
}

} // namespace
} // namespace client::test
