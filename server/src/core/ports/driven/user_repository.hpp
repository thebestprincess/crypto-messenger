#ifndef SERVER_PORTS_DRIVEN_USER_REPOSITORY_HPP
#define SERVER_PORTS_DRIVEN_USER_REPOSITORY_HPP

#include "core/domain/user/user.hpp"
#include "core/domain/user/login.hpp"
#include "shared/ids.hpp"
#include "core/domain/shared/errors.hpp"

#include <expected>
#include <optional>

namespace server::ports::driven
{

class IUserRepository
{
public:
    virtual ~IUserRepository() = default;

    virtual auto save(const domain::User& user)
        -> std::expected<shd::UserId, domain::RepoError> = 0;

    virtual auto find_by_id(shd::UserId id) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> = 0;

    virtual auto find_by_login(const domain::Login& login) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> = 0;

    virtual auto remove(shd::UserId id)
        -> std::expected<bool, domain::RepoError> = 0;
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_USER_REPOSITORY_HPP
