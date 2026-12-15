#ifndef CLIENT_PORTS_DRIVING_CHAT_KEY_EXCHANGE_HPP
#define CLIENT_PORTS_DRIVING_CHAT_KEY_EXCHANGE_HPP

#include "core/ports/dto/server_dtos.hpp"

namespace client::ports::driving
{

class IChatKeyExchange
{
public:
    virtual ~IChatKeyExchange() = default;

    [[nodiscard]] virtual auto prepare(shd::ChatId chat) -> ServerResult<shd::DhPublicKey> = 0;

    // Returns false if this profile has no local exchange for the chat.
    [[nodiscard]] virtual auto complete(shd::ChatId chat, const shd::DhPublicKey& peer_key)
        -> ServerResult<bool> = 0;

    [[nodiscard]] virtual auto has_key(shd::ChatId chat) const -> bool = 0;

    [[nodiscard]] virtual auto close(shd::ChatId chat) -> ServerResult<void> = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_PORTS_DRIVING_CHAT_KEY_EXCHANGE_HPP
