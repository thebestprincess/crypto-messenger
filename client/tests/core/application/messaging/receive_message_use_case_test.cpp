#include "core/application/messaging/receive_message_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/messaging_mocks.hpp"
#include "core/support/chat_mocks.hpp"
#include "core/support/message_fixtures.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

class ReceiveMessageUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::LocalChatRepository> chats;
    StrictMock<mock::LocalMessageRepository> messages;
    StrictMock<mock::SessionKeyReader> keys;
    StrictMock<mock::CryptoProvider> crypto;
    StrictMock<mock::FileSystem> files;
    StrictMock<mock::TransferControl> transfers;
    app::ReceiveMessageUseCase use_case {chats, messages, keys, crypto, files, transfers};
    StrictMock<testing::MockFunction<ports::ServerResult<void>()>> confirm;

    void expect_new_message(std::unique_ptr<StrictMock<mock::MessageCipher>> cipher)
    {
        EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
        EXPECT_CALL(messages, find_by_id(chat_id, peer_id, message_id)).WillOnce(Return(std::nullopt));
        EXPECT_CALL(keys, read_key(chat_id)).WillOnce(Return(shd::SecureBuffer{16UZ}));
        EXPECT_CALL(crypto, open(shd::ChatConfig{}, testing::SizeIs(16)))
            .WillOnce(Return(std::unique_ptr<ports::driven::IMessageCipher>{std::move(cipher)}));
    }
};

TEST_F(ReceiveMessageUseCaseTest, SkipsAlreadyStoredMessageWithoutDecryptingAgain)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
    EXPECT_CALL(messages, find_by_id(chat_id, peer_id, message_id)).WillOnce(Return(local_message()));

    const auto result { use_case.execute(fragment(), {}, confirm.AsStdFunction()) };
    ASSERT_TRUE(result);
    EXPECT_FALSE(*result);
}

TEST_F(ReceiveMessageUseCaseTest, DecryptsAndSavesIncomingText)
{
    using RepoError = ports::driven::LocalMessageRepositoryError;
    testing::InSequence order;
    auto cipher { std::make_unique<StrictMock<mock::MessageCipher>>() };
    auto* opened { cipher.get() };
    expect_new_message(std::move(cipher));
    EXPECT_CALL(*opened, decrypt(testing::SizeIs(16), testing::Optional(_), true, testing::Eq(std::nullopt)))
        .WillOnce(Return(ports::driven::CipherChunk{{std::byte{'h'}, std::byte{'i'}}, std::nullopt}));
    EXPECT_CALL(messages, save(_)).WillOnce(Return(std::expected<void, RepoError>{}));

    const auto result { use_case.execute(fragment(), {}, confirm.AsStdFunction()) };
    ASSERT_TRUE(result);
    ASSERT_TRUE(*result);
    EXPECT_EQ((**result).sender(), peer_id);
    EXPECT_EQ((**result).direction(), domain::LocalMessage::Direction::Incoming);
    EXPECT_THAT((**result).payload(), testing::VariantWith<std::string>("hi"));
}

TEST_F(ReceiveMessageUseCaseTest, WritesFileChunksAndKeepsFileAfterFinalAcknowledgement)
{
    using RepoError = ports::driven::LocalMessageRepositoryError;
    testing::InSequence order;
    auto cipher { std::make_unique<StrictMock<mock::MessageCipher>>() };
    auto* opened { cipher.get() };
    expect_new_message(std::move(cipher));
    auto incoming { std::make_unique<StrictMock<mock::IncomingFile>>() };
    auto* file { incoming.get() };
    EXPECT_CALL(files, create_incoming("file.bin"))
        .WillOnce(Return(std::unique_ptr<ports::driven::IIncomingFile>{std::move(incoming)}));
    EXPECT_CALL(*opened, decrypt(_, testing::Optional(_), false, _))
        .WillOnce(Return(ports::driven::CipherChunk{{std::byte{1}}, message_iv()}));
    EXPECT_CALL(*file, append(testing::ElementsAre(std::byte{1}))).WillOnce(Return(ports::ServerResult<void>{}));

    const auto first { use_case.execute(fragment(PayloadType::File, 0, false), {}, confirm.AsStdFunction()) };
    ASSERT_TRUE(first);
    EXPECT_FALSE(*first);

    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
    EXPECT_CALL(*opened, decrypt(_, testing::Optional(_), true, _))
        .WillOnce(Return(ports::driven::CipherChunk{{std::byte{2}}, std::nullopt}));
    EXPECT_CALL(*file, append(testing::ElementsAre(std::byte{2}))).WillOnce(Return(ports::ServerResult<void>{}));
    const std::filesystem::path path {"downloads/file.bin"};
    EXPECT_CALL(*file, publish()).WillOnce(Return(path));
    EXPECT_CALL(confirm, Call()).WillOnce(Return(ports::ServerResult<void>{}));
    EXPECT_CALL(messages, save(_)).WillOnce(Return(std::expected<void, RepoError>{}));
    EXPECT_CALL(*file, keep());

    const auto last { use_case.execute(fragment(PayloadType::File, 1, true), {}, confirm.AsStdFunction()) };
    ASSERT_TRUE(last);
    ASSERT_TRUE(*last);
    EXPECT_THAT((**last).payload(), testing::VariantWith<std::filesystem::path>(path));
}

} // namespace
} // namespace client::test
