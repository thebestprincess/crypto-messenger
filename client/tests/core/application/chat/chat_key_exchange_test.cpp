#include "core/application/chat/chat_key_exchange.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/chat_mocks.hpp"
#include "core/domain/crypto/key_exchange_service.hpp"
#include <array>

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

class ChatKeyExchangeTest : public testing::Test
{
protected:
    StrictMock<mock::LocalChatRepository> chats;
    StrictMock<mock::SessionKeyStore> store;
    app::ChatKeyExchange exchange { chats, store };
};

TEST_F(ChatKeyExchangeTest, RestoresPersistedSessionKeyAndClearsItOnClose)
{
    const std::array<std::byte, 16> key_bytes {std::byte{1}};
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
    EXPECT_CALL(store, load(chat_id)).WillOnce([&]
    {
        return ports::driven::StoredChatKeys{public_key(), {}, public_key(std::byte{3}),
                                            shd::SecureBuffer::from_span(key_bytes)};
    });

    ASSERT_TRUE(exchange.prepare(chat_id));
    EXPECT_TRUE(exchange.has_key(chat_id));
    const auto key { exchange.read_key(chat_id) };
    ASSERT_TRUE(key);
    EXPECT_TRUE(std::ranges::equal(key->span(), key_bytes));

    EXPECT_CALL(store, erase(chat_id)).WillOnce(Return(ports::ServerResult<void>{}));
    ASSERT_TRUE(exchange.close(chat_id));
    EXPECT_TRUE(exchange.close(chat_id));
    EXPECT_FALSE(exchange.has_key(chat_id));
    const auto lost { exchange.read_key(chat_id) };
    ASSERT_FALSE(lost);
    EXPECT_EQ(lost.error().kind, ErrorKind::ChatClosed);
}

TEST_F(ChatKeyExchangeTest, RejectsActiveChatWithoutPersistedKeys)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat()));
    EXPECT_CALL(store, load(chat_id)).WillOnce(Return(std::nullopt));

    const auto result { exchange.prepare(chat_id) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::KeyExchange);
    EXPECT_FALSE(exchange.has_key(chat_id));
}

TEST_F(ChatKeyExchangeTest, ReusesPreparedKeyWithoutWritingAgain)
{
    EXPECT_CALL(chats, find_by_id(chat_id)).WillOnce(Return(local_chat(State::Created)));
    EXPECT_CALL(store, load(chat_id)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(store, save(chat_id, _)).WillOnce([](shd::ChatId, const ports::driven::StoredChatKeys& keys)
    {
        EXPECT_EQ(keys.private_key.size(), domain::DhService::private_key_size);
        EXPECT_FALSE(keys.peer_key);
        EXPECT_TRUE(keys.session_key.empty());
        return ports::ServerResult<void>{};
    });

    const auto first { exchange.prepare(chat_id) };
    const auto second { exchange.prepare(chat_id) };
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    EXPECT_THAT(second->key(), testing::ElementsAreArray(first->key()));
}

} // namespace
} // namespace client::test
