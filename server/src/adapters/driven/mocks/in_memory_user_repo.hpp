#ifndef SERVER_ADAPTERS_DRIVEN_IN_MEMORY_USER_REPO_HPP
#define SERVER_ADAPTERS_DRIVEN_IN_MEMORY_USER_REPO_HPP

#include "core/domain/user/login.hpp"
#include "core/domain/user/user.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <unordered_map>
#include <expected>
#include <optional>
#include <shared_mutex>
#include <atomic>

namespace server::adapters::driven
{

class InMemoryUserRepository final : public ports::driven::IUserRepository
{
public:
    using repo_type_id = std::unordered_map<shd::UserId, domain::User>;
    using repo_type_login = std::unordered_map<std::string, shd::UserId>;

private:
    mutable std::shared_mutex mtx_{};
    repo_type_id users_{};
    repo_type_login login_index_{};
    mutable std::atomic<std::uint64_t> next_id_ { 1 };

public:
    ~InMemoryUserRepository() = default;

    auto next_id() const noexcept
        -> std::expected<shd::UserId, domain::RepoError> override;

    auto save(const domain::User& user)
        -> std::expected<bool, domain::RepoError> override;

    auto find_by_id(shd::UserId id) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> override;

    auto find_by_login(const domain::Login& login) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> override;

    auto remove(shd::UserId id)
        -> std::expected<bool, domain::RepoError> override;
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_IN_MEMORY_USER_REPO_HPP
