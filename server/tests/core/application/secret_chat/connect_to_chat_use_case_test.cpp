#include "core/application/secret_chat/connect_to_chat_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/mocks.hpp"

namespace server::test
{
namespace
{

using testing::_;
using testing::NiceMock;
using testing::Return;
using testing::StrictMock;

class ConnectToChatUseCaseTest : public testing::Test
{
protected:
    using State = domain::SecretChat::State;

    StrictMock<MockSecretChatRepository> chats;
    StrictMock<MockChatConnectionRegistry> connections;
    StrictMock<MockEventPublisher> events;
    NiceMock<MockLogger> logger;
    app::ConnectToChatUseCase use_case { chats, connections, events, logger };
};

TEST_F(ConnectToChatUseCaseTest, PersistsFirstKeyAndAttachesCallerWithoutNotifyingPeer)
{
    testing::InSequence order;
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Created)));
    EXPECT_CALL(chats, update(_, State::Created))
        .WillOnce([](const domain::SecretChat& chat, State) -> std::expected<void, domain::RepoError>
        {
            EXPECT_EQ(chat.state(), State::Waiting_for_peer);
            EXPECT_THAT(chat.members()[0].public_key(),
                        testing::Optional(testing::Property(&shd::DhPublicKey::key,
                            testing::ElementsAreArray(key_bytes(std::byte{1})))));
            EXPECT_FALSE(chat.members()[1].public_key());
            return {};
        });
    EXPECT_CALL(connections, attach(chat_id, alice)).WillOnce(Return(true));

    const auto result { use_case.execute({alice, chat_id, key_bytes(std::byte{1})}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->state, ports::ChatState::CHAT_STATE_WAITING_FOR_PEER);
    EXPECT_FALSE(result->peer_dh_public_key);
}

TEST_F(ConnectToChatUseCaseTest, RetriesConflictAndNotifiesPeerOnlyAfterSuccessfulUpdate)
{
    testing::InSequence order;
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Created)));
    EXPECT_CALL(chats, update(_, State::Created))
        .WillOnce(Return(std::unexpected(domain::RepoError::Conflict)));
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Waiting_for_peer)));
    EXPECT_CALL(chats, update(testing::Property(&domain::SecretChat::state, State::Active),
                              State::Waiting_for_peer))
        .WillOnce(Return(std::expected<void, domain::RepoError>{}));
    EXPECT_CALL(events, publish(_)).WillOnce([](const Event& event)
    {
        EXPECT_EQ(event.recipient, alice);
        const auto* joined { std::get_if<PeerJoined>(&event.payload) };
        ASSERT_NE(joined, nullptr);
        EXPECT_EQ(joined->chat, chat_id);
        EXPECT_EQ(joined->peer_dh_public_key, key_bytes(std::byte{2}));
    });
    EXPECT_CALL(connections, attach(chat_id, bob)).WillOnce(Return(true));

    const auto result { use_case.execute({bob, chat_id, key_bytes(std::byte{2})}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->state, ports::ChatState::CHAT_STATE_ACTIVE);
    EXPECT_EQ(result->peer_dh_public_key, key_bytes(std::byte{1}));
}

TEST_F(ConnectToChatUseCaseTest, ReattachesWithSameKeyWithoutUpdatingChat)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Active)));
    EXPECT_CALL(connections, attach(chat_id, alice)).WillOnce(Return(true));

    const auto result { use_case.execute({alice, chat_id, key_bytes(std::byte{1})}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->peer_dh_public_key, key_bytes(std::byte{2}));
}

TEST_F(ConnectToChatUseCaseTest, RejectsMalformedKeyBeforeRepositoryAccess)
{
    EXPECT_EQ(use_case.execute({alice, chat_id, {}}),
              std::unexpected(domain::ChatError::InvalidDhPublicKey));
}

TEST_F(ConnectToChatUseCaseTest, RejectsNonMemberWithoutUpdatingOrAttaching)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Created)));

    EXPECT_EQ(use_case.execute({outsider, chat_id, key_bytes(std::byte{3})}),
              std::unexpected(domain::ChatError::NotAChatMember));
}

} // namespace
} // namespace server::test
