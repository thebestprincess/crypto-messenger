#ifndef CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP
#define CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP

#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driven/session_key_reader.hpp"
#include "core/ports/driven/session_key_store.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"
#include "shared/secure_buffer.hpp"

#include <mutex>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace client::app
{

class ChatKeyExchange final : public ports::driving::IChatKeyExchange,
                              public ports::driven::ISessionKeyReader
{
public:
    ChatKeyExchange(ports::driven::ILocalChatRepository& chats, ports::driven::ISessionKeyStore& store);

    [[nodiscard]] auto prepare(shd::ChatId chat)
        -> ports::ServerResult<shd::DhPublicKey> override;
    [[nodiscard]] auto complete(shd::ChatId chat, const shd::DhPublicKey& peer_key)
        -> ports::ServerResult<bool> override;
    [[nodiscard]] auto has_key(shd::ChatId chat) const
        -> bool override;
    [[nodiscard]] auto read_key(shd::ChatId chat) const
        -> ports::ServerResult<shd::SecureBuffer> override;
    [[nodiscard]] auto close(shd::ChatId chat) -> ports::ServerResult<void> override;

private:
    using Exchange = ports::driven::StoredChatKeys;

    ports::driven::ILocalChatRepository& chats_;
    ports::driven::ISessionKeyStore& store_;
    mutable std::mutex mutex_;
    std::unordered_map<shd::ChatId, std::optional<Exchange>> exchanges_;
    std::unordered_set<shd::ChatId> cleared_;
};

} // namespace client::app

#endif // CLIENT_APP_CHAT_CHAT_KEY_EXCHANGE_HPP
