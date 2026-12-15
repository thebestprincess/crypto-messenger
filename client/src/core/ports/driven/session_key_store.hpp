#pragma once

#include "core/ports/dto/server_dtos.hpp"
#include "shared/secure_buffer.hpp"

namespace client::ports::driven
{

struct StoredChatKeys
{
    shd::DhPublicKey public_key;
    shd::SecureBuffer private_key;
    std::optional<shd::DhPublicKey> peer_key;
    shd::SecureBuffer session_key;
};

class ISessionKeyStore
{
public:
    virtual ~ISessionKeyStore() = default;

    [[nodiscard]] virtual auto load(shd::ChatId chat) -> ServerResult<std::optional<StoredChatKeys>> = 0;
    [[nodiscard]] virtual auto save(shd::ChatId chat, const StoredChatKeys& keys) -> ServerResult<void> = 0;
    [[nodiscard]] virtual auto erase(shd::ChatId chat) -> ServerResult<void> = 0;
};

} // namespace client::ports::driven
