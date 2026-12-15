#include "in_memory_chat_connection_registry.hpp"
#include "shared/ids.hpp"
#include <algorithm>
#include <mutex>

namespace server::ports::driven
{
auto InMemoryChatConnectionRegistry::attach(
    shd::ChatId chat,
    shd::UserId user
)
    -> std::expected<bool, domain::RegistryError>
{
    std::unique_lock lock(mtx_);

    const auto [it, inserted] { connections_.try_emplace(chat, 1UZ, user) };
    if (inserted)
    {
        return true;
    }
    if (std::ranges::contains(it->second, user))
    {
        return false;
    }

    it->second.push_back(user);
    return true;
}

auto InMemoryChatConnectionRegistry::detach(
    shd::ChatId chat,
    shd::UserId user
)
    -> std::expected<bool, domain::RegistryError>
{
    std::unique_lock lock(mtx_);

    const auto it { connections_.find(chat) };
    if (it == connections_.end())
    {
        return false;
    }

    auto& users { it->second };
    const auto removed { std::erase(users, user) };
    if (users.empty())
    {
        connections_.erase(chat);
    }

    return removed != 0;
}

auto InMemoryChatConnectionRegistry::detach_all(shd::ChatId chat)
    -> std::expected<bool, domain::RegistryError>
{
    std::unique_lock lock(mtx_);

    const auto it { connections_.find(chat) };
    if (it == connections_.end())
    {
        return false;
    }

    connections_.erase(it);
    return true;
}

auto InMemoryChatConnectionRegistry::is_attached(
    shd::ChatId chat,
    shd::UserId user
) const
    -> std::expected<bool, domain::RegistryError>
{
    std::shared_lock lock(mtx_);
    const auto it { connections_.find(chat) };
    return it != connections_.end() && std::ranges::contains(it->second, user);
}

} // namespace server::ports::driven
