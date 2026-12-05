#include "pg_user_repository.hpp"
#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/domain/user/password_hash.hpp"
#include "shared/ids.hpp"

#include <exception>
#include <expected>

namespace server::adapters::driven
{

PgUserRepository::PgUserRepository(
    ports::driven::ILogger& logger,
    PgConnectionPool& pool
)
    : pool_(pool)
    , logger_(logger)
{}

auto PgUserRepository::save(const domain::User& user)
    -> std::expected<shd::UserId, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        if (!user.id())
        {
            const auto res {
                tx.exec(
                    R"(
                        INSERT INTO users (login, password_hash, status)
                        VALUES ($1, $2, $3)
                        RETURNING id
                    )",
                    pqxx::params {
                        user.login().login(),
                        user.password_hash().hash_sv(),
                        domain::User::status_to_sv(user.status())
                    }
                ).one_row()
            };

            const auto new_id_res { shd::UserId::create(res[0].as<std::uint64_t>()) };
            if (!new_id_res)
            {
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            tx.commit();

            logger_.info("Postgres: Insert new user (user_id={}) into users", new_id_res->value());
            return *new_id_res;
        }
        else if (user.id().has_value())
        {
            const auto res {
                tx.exec(
                    R"(
                        UPDATE users
                        SET login = $1, password_hash = $2, status = $3
                        WHERE id = $4
                        RETURNING id
                    )",
                    pqxx::params {
                        user.login().login(),
                        user.password_hash().hash_sv(),
                        domain::User::status_to_sv(user.status()),
                        user.id().value()
                    }
                ).one_row()
            };

            const auto updated_id_res { shd::UserId::create(res[0].as<std::uint64_t>()) };
            if (!updated_id_res)
            {
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            tx.commit();

            logger_.info("Postgres: update user (user_id={}) in users", updated_id_res->value());
            return *updated_id_res;
        }

        return std::unexpected(domain::RepoError::CorruptedData);
    }
    catch (const pqxx::unique_violation&)
    {
        return std::unexpected(domain::RepoError::AlreadyExists);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in save user: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgUserRepository::find_by_id(shd::UserId id) const
    -> std::expected<std::optional<domain::User>, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::read_transaction tx(*(*cx_res));

        const auto row {
            tx.exec(
                R"(
                    SELECT id, login, password_hash, status
                    FROM users
                    WHERE id = $1
                )",
                pqxx::params{ id.value() }
            ).opt_row()
        };
        if (!row)
        {
            return std::nullopt;
        }

        const auto id_res { shd::UserId::create((*row)["id"].as<std::uint64_t>()) };
        const auto login_res { domain::Login::create((*row)["login"].as<std::string>()) };
        const auto hash_res { domain::PasswordHash::restore((*row)["password_hash"].as<std::string>()) };
        const auto status_res { domain::User::status_from_string((*row)["status"].as<std::string>()) };

        if (!id_res || !login_res || !hash_res || !status_res)
        {
            logger_.error("Corrupted user row in DB for id={}", id.value());
            return std::unexpected(domain::RepoError::CorruptedData);
        }

        return domain::User::restore(*id_res, *login_res, *hash_res, *status_res);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find by id: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgUserRepository::find_by_login(const domain::Login& login) const
    -> std::expected<std::optional<domain::User>, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::read_transaction tx(*(*cx_res));

        const auto row {
            tx.exec(
                R"(
                    SELECT id, login, password_hash, status
                    FROM users
                    WHERE login = $1
                )",
                pqxx::params{ login.login() }
            ).opt_row()
        };
        if (!row)
        {
            return std::nullopt;
        }

        const auto id_res { shd::UserId::create((*row)["id"].as<std::uint64_t>()) };
        const auto login_res { domain::Login::create((*row)["login"].as<std::string>()) };
        const auto hash_res { domain::PasswordHash::restore((*row)["password_hash"].as<std::string>()) };
        const auto status_res { domain::User::status_from_string((*row)["status"].as<std::string>()) };

        if (!id_res || !login_res || !hash_res || !status_res)
        {
            logger_.error("Corrupted user row in DB for login={}", login.login());
            return std::unexpected(domain::RepoError::CorruptedData);
        }

        return domain::User::restore(*id_res, *login_res, *hash_res, *status_res);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find by login: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgUserRepository::remove(shd::UserId id)
    -> std::expected<bool, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        const auto res {
            tx.exec(
                R"(
                    DELETE FROM users
                    WHERE id = $1
                )",
                pqxx::params { id.value() }
            )
        };
        if (res.affected_rows() > 1)
        {
            return std::unexpected(domain::RepoError::RemoveFailure);
        }

        tx.commit();

        return (res.affected_rows() == 1) ? true : false;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in remove user by id: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

} // namespace server::adapters::driven
