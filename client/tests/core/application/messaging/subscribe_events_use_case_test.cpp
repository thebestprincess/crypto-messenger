#include "core/application/messaging/subscribe_events_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/messaging_mocks.hpp"
#include "core/support/chat_mocks.hpp"
#include "core/application/chat/local_chat_sync.hpp"
#include "core/application/messaging/receive_message_use_case.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

class SubscribeEventsUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::SubscribeEvents> remote;
    StrictMock<mock::GetMyChats> chat_service;
    StrictMock<mock::LocalChatRepository> chats;
    StrictMock<mock::LocalMessageRepository> messages;
    StrictMock<mock::ChatKeyExchange> exchange;
    StrictMock<mock::SessionKeyReader> keys;
    StrictMock<mock::CryptoProvider> crypto;
    StrictMock<mock::FileSystem> files;
    StrictMock<mock::TransferControl> transfers;
    StrictMock<mock::AckFragment> ack;
    app::LocalChatSync sync {chat_service, chats};
    app::ReceiveMessageUseCase receive {chats, messages, keys, crypto, files, transfers};
    app::SubscribeEventsUseCase use_case {remote, sync, exchange, receive, ack, transfers};
    const shd::SessionToken token {"test-session"};
};

TEST_F(SubscribeEventsUseCaseTest, RejectsSubscriptionWithoutEventCallback)
{
    const auto result { use_case.execute(token, {}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::InvalidRequest);
}

TEST_F(SubscribeEventsUseCaseTest, UpdatesClosedChatAndErasesKeysBeforeNotifyingSubscriber)
{
    using RepoError = ports::driven::LocalChatRepositoryError;
    testing::InSequence order;
    ports::driven::EventStreamCallbacks callbacks;
    EXPECT_CALL(remote, subscribe_events(testing::Ref(token), _))
        .WillOnce([&](const auto&, ports::driven::EventStreamCallbacks received)
        {
            callbacks = std::move(received);
            return std::make_unique<ports::IEventSubscription>();
        });
    StrictMock<testing::MockFunction<void(const ports::ServerEvent&)>> notify;
    const auto subscription { use_case.execute(token, {notify.AsStdFunction(), {}}) };
    ASSERT_TRUE(subscription);
    ASSERT_TRUE(*subscription);
    ASSERT_TRUE(callbacks.on_event);

    EXPECT_CALL(exchange, close(chat_id)).WillOnce(Return(ports::ServerResult<void>{}));
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
    EXPECT_CALL(chats, update(_, testing::Property(&domain::LocalChat::state, State::Closed)))
        .WillOnce(Return(std::expected<void, RepoError>{}));
    EXPECT_CALL(notify, Call(testing::VariantWith<ports::ChatClosed>(
        testing::Field(&ports::ChatClosed::chat, chat_id))));

    EXPECT_TRUE(callbacks.on_event(ports::ChatClosed{chat_id}));
}

} // namespace
} // namespace client::test
