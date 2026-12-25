#include "core/application/messaging/send_message_use_case.hpp"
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

class SendMessageUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::LocalChatRepository> chats;
    StrictMock<mock::LocalMessageRepository> messages;
    StrictMock<mock::SessionKeyReader> keys;
    StrictMock<mock::CryptoProvider> crypto;
    StrictMock<mock::FileSystem> files;
    StrictMock<mock::SendFragment> fragments;
    StrictMock<mock::TransferControl> transfers;
    app::SendMessageUseCase use_case {
        chats, messages, keys, crypto, files, fragments, transfers,
        {16UZ, std::chrono::milliseconds{0}, std::chrono::milliseconds{0}, std::chrono::milliseconds{0}}
    };
    const shd::SessionToken token {"test-session"};

    void expect_cipher(std::unique_ptr<StrictMock<mock::MessageCipher>> cipher)
    {
        EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
        EXPECT_CALL(keys, read_key(chat_id)).WillOnce(Return(shd::SecureBuffer{16UZ}));
        EXPECT_CALL(crypto, open(shd::ChatConfig{}, testing::SizeIs(16)))
            .WillOnce(Return(std::unique_ptr<ports::driven::IMessageCipher>{std::move(cipher)}));
    }
};

TEST_F(SendMessageUseCaseTest, RejectsClosedChatWithoutReadingKeys)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Closed)));

    const auto result { use_case.execute(token, {chat_id, domain::PlainText::create("hello")}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::InvalidRequest);
}

TEST_F(SendMessageUseCaseTest, EncryptsTextAndStoresItAfterServerAcceptsFragment)
{
    using RepoError = ports::driven::LocalMessageRepositoryError;
    testing::InSequence order;
    auto cipher { std::make_unique<StrictMock<mock::MessageCipher>>() };
    auto* opened { cipher.get() };
    expect_cipher(std::move(cipher));
    const auto plain { domain::PlainText::create("hello") };
    const std::vector<std::byte> encrypted(16, std::byte{9});
    EXPECT_CALL(*opened, encrypt(testing::ElementsAreArray(plain.bytes()), testing::Optional(_), true))
        .WillOnce(Return(ports::driven::CipherChunk{encrypted, std::nullopt}));

    std::optional<shd::MessageId> sent;
    EXPECT_CALL(fragments, send_fragment(testing::Ref(token), _, _))
        .WillOnce([&](const auto&, const ports::SendFragmentCommand& fragment, std::stop_token)
        {
            EXPECT_EQ(fragment.chat, chat_id);
            EXPECT_EQ(fragment.payload_type, PayloadType::Text);
            EXPECT_EQ(fragment.chunk_index, 0U);
            EXPECT_TRUE(fragment.is_last_chunk);
            EXPECT_TRUE(fragment.iv);
            EXPECT_THAT(fragment.ciphertext, testing::ElementsAreArray(encrypted));
            sent = fragment.message;
            return sender_id;
        });
    EXPECT_CALL(messages, save(_)).WillOnce([&](const domain::LocalMessage& message)
    {
        EXPECT_EQ(message.id(), sent);
        EXPECT_EQ(message.sender(), sender_id);
        EXPECT_EQ(message.direction(), domain::LocalMessage::Direction::Outgoing);
        EXPECT_THAT(message.payload(), testing::VariantWith<std::string>("hello"));
        return std::expected<void, RepoError>{};
    });

    const auto result { use_case.execute(token, {chat_id, plain}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, sent);
}

TEST_F(SendMessageUseCaseTest, SendsFileNameAndIvOnceAndWaitsForDeliveryBeforeSaving)
{
    using RepoError = ports::driven::LocalMessageRepositoryError;
    testing::InSequence order;
    auto cipher { std::make_unique<StrictMock<mock::MessageCipher>>() };
    auto* opened { cipher.get() };
    expect_cipher(std::move(cipher));

    auto source { std::make_unique<StrictMock<mock::FileSource>>() };
    auto* file { source.get() };
    const std::filesystem::path path {"files/file.bin"};
    EXPECT_CALL(files, open_source(path))
        .WillOnce(Return(std::unique_ptr<ports::driven::IFileSource>{std::move(source)}));
    EXPECT_CALL(*file, path()).WillOnce(testing::ReturnRef(path));
    EXPECT_CALL(*file, size()).WillOnce(Return(17));
    EXPECT_CALL(*file, read(testing::SizeIs(16))).WillOnce(Return(ports::driven::FileRead{16, false}));
    const auto next_iv { message_iv() };
    EXPECT_CALL(*opened, encrypt(testing::SizeIs(16), testing::Optional(_), false))
        .WillOnce(Return(ports::driven::CipherChunk{std::vector<std::byte>(16), next_iv}));

    std::optional<shd::MessageId> sent;
    EXPECT_CALL(fragments, send_fragment(testing::Ref(token), _, _))
        .WillOnce([&](const auto&, const ports::SendFragmentCommand& fragment, std::stop_token)
        {
            EXPECT_EQ(fragment.payload_type, PayloadType::File);
            EXPECT_EQ(fragment.chunk_index, 0U);
            EXPECT_FALSE(fragment.is_last_chunk);
            EXPECT_EQ(fragment.file_name, "file.bin");
            EXPECT_TRUE(fragment.iv);
            sent = fragment.message;
            return sender_id;
        });
    EXPECT_CALL(*file, read(testing::SizeIs(16))).WillOnce(Return(ports::driven::FileRead{1, true}));
    EXPECT_CALL(*opened, encrypt(testing::SizeIs(1), testing::Optional(_), true))
        .WillOnce(Return(ports::driven::CipherChunk{std::vector<std::byte>(16), std::nullopt}));
    EXPECT_CALL(fragments, send_fragment(testing::Ref(token), _, _))
        .WillOnce([&](const auto&, const ports::SendFragmentCommand& fragment, std::stop_token)
        {
            EXPECT_EQ(fragment.message, sent);
            EXPECT_EQ(fragment.chunk_index, 1U);
            EXPECT_TRUE(fragment.is_last_chunk);
            EXPECT_FALSE(fragment.file_name);
            EXPECT_FALSE(fragment.iv);
            return sender_id;
        });
    EXPECT_CALL(transfers, file_delivered(testing::Ref(token), chat_id, _, _))
        .WillOnce([&](const auto&, shd::ChatId, shd::MessageId id, std::stop_token)
        {
            EXPECT_EQ(id, sent);
            return true;
        });
    EXPECT_CALL(*file, path()).WillOnce(testing::ReturnRef(path));
    EXPECT_CALL(messages, save(_)).WillOnce([&](const domain::LocalMessage& message)
    {
        EXPECT_THAT(message.payload(), testing::VariantWith<std::filesystem::path>(path));
        EXPECT_EQ(message.id(), sent);
        return std::expected<void, RepoError>{};
    });

    const auto result { use_case.execute(token, {chat_id, path}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, sent);
}

} // namespace
} // namespace client::test
