#ifndef SERVER_PORTS_DRIVEN_CHAT_CONNECTION_REGISTRY_HPP
#define SERVER_PORTS_DRIVEN_CHAT_CONNECTION_REGISTRY_HPP

#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <expected>

namespace server::ports::driven
{

class IChatConnectionRegistry
{
public:
    virtual ~IChatConnectionRegistry() = default;

    [[nodiscard]] virtual auto attach(shd::ChatId chat, shd::UserId user)
        -> std::expected<bool, domain::RegistryError> = 0;

    [[nodiscard]] virtual auto detach(shd::ChatId chat, shd::UserId user)
        -> std::expected<bool, domain::RegistryError> = 0;

    [[nodiscard]] virtual auto detach_all(shd::ChatId chat)
        -> std::expected<bool, domain::RegistryError> = 0;

    [[nodiscard]] virtual auto is_attached(shd::ChatId chat, shd::UserId user) const
        -> std::expected<bool, domain::RegistryError> = 0;
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_CHAT_CONNECTION_REGISTRY_HPP
