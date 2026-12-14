#ifndef CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP
#define CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP

#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"
#include "shared/secure_buffer.hpp"

#include <mutex>
#include <optional>
#include <unordered_map>

namespace client::app
{

class ChatKeyExchange final : public ports::driving::IChatKeyExchange
{
public:
    explicit ChatKeyExchange(ports::driven::ILocalChatRepository& chats);

    [[nodiscard]] auto prepare(shd::ChatId chat)
        -> ports::ServerResult<shd::DhPublicKey> override;
    [[nodiscard]] auto complete(shd::ChatId chat, const shd::DhPublicKey& peer_key)
        -> ports::ServerResult<bool> override;
    [[nodiscard]] auto has_key(shd::ChatId chat) const
        -> bool override;
    void close(shd::ChatId chat) override;

private:
    struct Exchange
    {
        shd::DhPublicKey public_key;
        shd::SecureBuffer private_key;
        std::optional<shd::DhPublicKey> peer_key;
        shd::SecureBuffer session_key;
    };

    ports::driven::ILocalChatRepository& chats_;
    mutable std::mutex mutex_;
    std::unordered_map<shd::ChatId, std::optional<Exchange>> exchanges_;
};

} // namespace client::app

#endif // CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP
