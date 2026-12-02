#ifndef SERVER_ADAPTERS_DRIVEN_PG_USER_REPOSITORY_HPP
#define SERVER_ADAPTERS_DRIVEN_PG_USER_REPOSITORY_HPP

#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "shared/ids.hpp"

namespace server::adapters::driven
{

class PgUserRepository final : public ports::driven::IUserRepository
{
    PgConnectionPool& pool_;
    ports::driven::ILogger& logger_;

public:
    PgUserRepository(
        ports::driven::ILogger& logger,
        PgConnectionPool& pool
    );

    auto save(const domain::User& user)
        -> std::expected<shd::UserId, domain::RepoError> override;

    auto find_by_id(shd::UserId id) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> override;

    auto find_by_login(const domain::Login& login) const
        -> std::expected<std::optional<domain::User>, domain::RepoError> override;

    auto remove(shd::UserId id)
        -> std::expected<bool, domain::RepoError> override;
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_PG_USER_REPOSITORY_HPP
