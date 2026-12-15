#pragma once

#include "core/ports/driven/session_key_store.hpp"

namespace client::adapters::driven
{

class SecretServiceKeyStore final : public ports::driven::ISessionKeyStore
{
public:
    explicit SecretServiceKeyStore(std::string profile);

    [[nodiscard]] auto load(shd::ChatId chat)
        -> ports::ServerResult<std::optional<ports::driven::StoredChatKeys>> override;
    [[nodiscard]] auto save(shd::ChatId chat, const ports::driven::StoredChatKeys& keys)
        -> ports::ServerResult<void> override;
    [[nodiscard]] auto erase(shd::ChatId chat)
        -> ports::ServerResult<void> override;

private:
    std::string profile_;
};

} // namespace client::adapters::driven
