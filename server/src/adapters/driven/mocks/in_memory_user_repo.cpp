#include "in_memory_user_repo.hpp"
#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <atomic>
#include <expected>
#include <shared_mutex>
#include <mutex>

namespace server::adapters::driven
{
auto InMemoryUserRepository::save(const domain::User& user)
    -> std::expected<shd::UserId, domain::RepoError>
{
    std::unique_lock lock(mtx_);

    const auto new_id_res { shd::UserId::create(next_id_.fetch_add(1, std::memory_order_relaxed)) };
    if (!new_id_res)
    {
        return std::unexpected(domain::RepoError::SaveFailure);
    }

    users_.insert_or_assign(*new_id_res, user);
    login_index_.insert_or_assign(std::string(user.login().login()), user.id());

    return *new_id_res;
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
