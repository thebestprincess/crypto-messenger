#include "in_memory_user_repo.hpp"
#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <shared_mutex>
#include <mutex>

namespace server::adapters::driven
{
auto InMemoryUserRepository::next_id() const noexcept
    -> std::expected<shd::UserId, domain::RepoError>
{
    auto next_user_id = shd::UserId::create(
        next_id_.fetch_add(1, std::memory_order_relaxed)
    );
    if (!next_user_id)
    {
        return std::unexpected(domain::RepoError::UnableToGetNextUserId);
    }
    return *next_user_id;
}

auto InMemoryUserRepository::save(const domain::User& user)
    -> std::expected<bool, domain::RepoError>
{
    std::unique_lock lock(mtx_);
    users_.insert_or_assign(user.id(), user);
    login_index_.insert_or_assign(std::string(user.login().login()), user.id());
    return true;
}


auto InMemoryUserRepository::find_by_id(shd::UserId id) const
    -> std::expected<std::optional<domain::User>, domain::RepoError>
{
    std::shared_lock lock(mtx_);
    auto result { users_.find(id) };
    if (result == users_.end())
    {
        return std::nullopt;
    }
    return result->second;
}

auto InMemoryUserRepository::find_by_login(const domain::Login& login) const
    -> std::expected<std::optional<domain::User>, domain::RepoError>
{
    std::shared_lock lock(mtx_);
    auto result { login_index_.find(std::string{ login.login() }) };
    if (result == login_index_.end())
    {
        return std::nullopt;
    }
    shd::UserId user_id { result->second };
    auto user_it = users_.find(user_id);
    if (user_it == users_.end())
    {
        return std::nullopt;
    }
    return user_it->second;
}

auto InMemoryUserRepository::remove(
    shd::UserId id
)
    -> std::expected<bool, domain::RepoError>
{
    std::unique_lock lock(mtx_);
    auto deleted_user { users_.find(id) };
    if (deleted_user != users_.end())
    {
        auto login { deleted_user->second.login().login() };
        login_index_.erase(std::string{ login });
    }
    users_.erase(id);
    return true;
}

} // namespace server::adapters::driven
