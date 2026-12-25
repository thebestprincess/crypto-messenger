#include "core/application/messaging/send_fragment_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/mocks.hpp"

#include <array>

namespace server::test
{
namespace
{

using testing::_;
using testing::NiceMock;
using testing::Return;
using testing::StrictMock;

class SendFragmentUseCaseTest : public testing::Test
{
protected:
    using Error = domain::MessageError;
    using PayloadType = shd::EncryptedFragment::PayloadType;
    using State = domain::SecretChat::State;

    StrictMock<MockSecretChatRepository> chats;
    StrictMock<MockMessageBroker> broker;
    StrictMock<MockChatConnectionRegistry> connections;
    std::mutex delivery_mutex;
    app::SendFragmentUseCase use_case { chats, broker, connections, delivery_mutex };

    const std::array<std::byte, 16> iv {std::byte{1}};
    const std::array<std::byte, 16> ciphertext {std::byte{2}};
    ports::driving::SendFragmentCommand request {
        alice, chat_id, message_id, 0, true, PayloadType::Text,
        std::span{iv}, ciphertext, std::nullopt
    };

    void expect_active_chat()
    {
        EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Active)));
    }
};

TEST_F(SendFragmentUseCaseTest, EnqueuesValidatedFragmentForPeer)
{
    expect_active_chat();
    EXPECT_CALL(connections, is_attached(chat_id, alice)).WillOnce(Return(true));
    EXPECT_CALL(connections, is_attached(chat_id, bob)).WillOnce(Return(true));
    EXPECT_CALL(broker, enqueue(bob, _))
        .WillOnce([this](shd::UserId, const shd::EncryptedFragment& fragment)
                      -> std::expected<void, BrokerError>
        {
            EXPECT_EQ(fragment.chat_id(), chat_id);
            EXPECT_EQ(fragment.sender_id(), alice);
            EXPECT_EQ(fragment.message_id(), message_id);
            EXPECT_EQ(fragment.payload_type(), PayloadType::Text);
            EXPECT_THAT(fragment.payload(), testing::ElementsAreArray(ciphertext));
            EXPECT_TRUE(fragment.iv());
            return {};
        });

    EXPECT_TRUE(use_case.execute(request));
}

TEST_F(SendFragmentUseCaseTest, RejectsInvalidTextMetadataBeforeLoadingChat)
{
    request.is_last_chunk = false;

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::InvalidFragment));
}

TEST_F(SendFragmentUseCaseTest, EnqueuesFileContinuationWithoutRepeatingIvOrName)
{
    expect_active_chat();
    request.payload_type = PayloadType::File;
    request.chunk_index = 1;
    request.iv = std::nullopt;
    EXPECT_CALL(connections, is_attached(chat_id, alice)).WillOnce(Return(true));
    EXPECT_CALL(connections, is_attached(chat_id, bob)).WillOnce(Return(true));
    EXPECT_CALL(broker, enqueue(bob, _))
        .WillOnce([](shd::UserId, const shd::EncryptedFragment& fragment)
                      -> std::expected<void, BrokerError>
        {
            EXPECT_EQ(fragment.payload_type(), PayloadType::File);
            EXPECT_EQ(fragment.chunk_index(), 1U);
            EXPECT_TRUE(fragment.is_last_chunk());
            EXPECT_FALSE(fragment.iv());
            EXPECT_FALSE(fragment.file_name());
            return {};
        });

    EXPECT_TRUE(use_case.execute(request));
}

TEST_F(SendFragmentUseCaseTest, RejectsUnrelatedSender)
{
    expect_active_chat();
    request.caller = outsider;

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::NotAChatMember));
}

TEST_F(SendFragmentUseCaseTest, RejectsClosedChatWithoutEnqueuing)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(stored_chat(State::Closed)));

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::ChatNotActive));
}

TEST_F(SendFragmentUseCaseTest, RejectsMissingIvForCbc)
{
    expect_active_chat();
    request.iv = std::nullopt;

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::InvalidIv));
}

TEST_F(SendFragmentUseCaseTest, RejectsDisconnectedPeerWithoutEnqueuing)
{
    expect_active_chat();
    EXPECT_CALL(connections, is_attached(chat_id, alice)).WillOnce(Return(true));
    EXPECT_CALL(connections, is_attached(chat_id, bob)).WillOnce(Return(false));

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::PeerDisconnected));
}

TEST_F(SendFragmentUseCaseTest, ReportsFullBroker)
{
    expect_active_chat();
    EXPECT_CALL(connections, is_attached(chat_id, alice)).WillOnce(Return(true));
    EXPECT_CALL(connections, is_attached(chat_id, bob)).WillOnce(Return(true));
    EXPECT_CALL(broker, enqueue(bob, _)).WillOnce(Return(std::unexpected(BrokerError::Full)));

    EXPECT_EQ(use_case.execute(request), std::unexpected(Error::BrokerFull));
}

} // namespace
} // namespace server::test
