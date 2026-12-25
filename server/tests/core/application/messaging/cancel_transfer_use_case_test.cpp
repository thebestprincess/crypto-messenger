#include "core/application/messaging/cancel_transfer_use_case.hpp"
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

class CancelTransferUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockSecretChatRepository> chats;
    StrictMock<MockMessageBroker> broker;
    app::CancelTransferUseCase use_case { chats, broker };
    const shd::TransferId transfer { chat_id, alice, message_id };
};

TEST_F(CancelTransferUseCaseTest, SenderCancelsOwnTransferForPeer)
{
    EXPECT_CALL(chats, find_by_id(chat_id))
        .WillOnce(Return(stored_chat(domain::SecretChat::State::Active)));
    EXPECT_CALL(broker, cancel_file(transfer, bob, true))
        .WillOnce(Return(std::expected<void, CancelTransferError>{}));

    EXPECT_TRUE(use_case.execute({alice, chat_id, message_id, std::nullopt}));
}

TEST_F(CancelTransferUseCaseTest, RecipientCancellationKeepsOriginalSenderInTransferId)
{
    EXPECT_CALL(chats, find_by_id(chat_id))
        .WillOnce(Return(stored_chat(domain::SecretChat::State::Active)));
    EXPECT_CALL(broker, cancel_file(transfer, bob, false))
        .WillOnce(Return(std::unexpected(CancelTransferError::Finished)));

    EXPECT_EQ(use_case.execute({bob, chat_id, message_id, alice}),
              std::unexpected(domain::MessageError::TransferFinished));
}

TEST_F(CancelTransferUseCaseTest, RejectsUnrelatedTransferSender)
{
    EXPECT_CALL(chats, find_by_id(chat_id))
        .WillOnce(Return(stored_chat(domain::SecretChat::State::Active)));

    EXPECT_EQ(use_case.execute({alice, chat_id, message_id, outsider}),
              std::unexpected(domain::MessageError::NotAChatMember));
}

} // namespace
} // namespace server::test
