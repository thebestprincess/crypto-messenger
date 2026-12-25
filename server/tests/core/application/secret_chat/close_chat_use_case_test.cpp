#include "core/application/secret_chat/close_chat_use_case.hpp"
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

class CloseChatUseCaseTest : public testing::Test
{
protected:
    using State = domain::SecretChat::State;

    StrictMock<MockSecretChatRepository> chats;
    StrictMock<MockChatConnectionRegistry> connections;
    StrictMock<MockEventPublisher> events;
    NiceMock<MockLogger> logger;
    app::CloseChatUseCase use_case { chats, connections, events, logger };
};

TEST_F(CloseChatUseCaseTest, PersistsClosureBeforeNotifyingBothMembersAndClearingConnections)
{
    testing::Expectation saved {
        EXPECT_CALL(chats, update(testing::Property(&domain::SecretChat::state, State::Closed),
                                  State::Active))
            .WillOnce(Return(std::expected<void, domain::RepoError>{}))
    };
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Active)));
    const auto closed_payload { testing::VariantWith<ChatClosed>(
        testing::Field(&ChatClosed::chat, chat_id)) };
    testing::ExpectationSet notified;
    for (const auto recipient : {alice, bob})
    {
        notified += EXPECT_CALL(events, publish(testing::AllOf(
            testing::Field(&Event::recipient, recipient),
            testing::Field(&Event::payload, closed_payload))))
            .After(saved);
    }
    EXPECT_CALL(connections, detach_all(chat_id)).After(notified).WillOnce(Return(true));

    EXPECT_TRUE(use_case.execute({alice, chat_id}));
}

TEST_F(CloseChatUseCaseTest, AlreadyClosedChatDoesNotPersistOrPublishAgain)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Closed)));
    EXPECT_CALL(connections, detach_all(chat_id)).WillOnce(Return(false));

    EXPECT_TRUE(use_case.execute({bob, chat_id}));
}

TEST_F(CloseChatUseCaseTest, RejectsNonMember)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Active)));

    EXPECT_EQ(use_case.execute({outsider, chat_id}),
              std::unexpected(domain::ChatError::NotAChatMember));
}

} // namespace
} // namespace server::test
