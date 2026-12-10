#ifndef SERVER_ADAPTERS_DRIVEN_IN_MEMORY_CHAT_CONNECTION_REGISTRY_HPP
#define SERVER_ADAPTERS_DRIVEN_IN_MEMORY_CHAT_CONNECTION_REGISTRY_HPP

#include "core/domain/shared/errors.hpp"
#include "core/ports/driven/chat_connection_registry.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

namespace server::ports::driven
{

class InMemoryChatConnectionRegistry final : public IChatConnectionRegistry
{
public:
    ~InMemoryChatConnectionRegistry();

    [[nodiscard]] auto attach(shd::ChatId chat, shd::UserId user)
        -> std::expected<bool, domain::RegistryError> override;

    [[nodiscard]] auto detach(shd::ChatId chat, shd::UserId user)
        -> std::expected<bool, domain::RegistryError> override;

    [[nodiscard]] auto detach_all(shd::ChatId chat)
        -> std::expected<bool, domain::RegistryError> override;

    [[nodiscard]] auto is_attached(shd::ChatId chat, shd::UserId user) const
        -> std::expected<bool, domain::RegistryError> override;

private:
    mutable std::shared_mutex mtx_{};
    std::unordered_map<shd::ChatId, std::vector<shd::UserId>> connections_{};
};

} // namespace server::ports::driven

#endif // SERVER_ADAPTERS_DRIVEN_IN_MEMORY_CHAT_CONNECTION_REGISTRY_HPP
