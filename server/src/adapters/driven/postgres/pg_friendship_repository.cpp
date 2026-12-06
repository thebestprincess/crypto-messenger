#include "pg_friendship_repository.hpp"
#include "core/domain/friendship/friendship.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/dto/friendship_dtos.hpp"
#include "shared/ids.hpp"
#include "pqxx_traits.hpp"

#include <expected>
#include <pqxx/pqxx>

#include <exception>
#include <vector>
#include <utility>

namespace server::adapters::driven
{

namespace
{
template <typename Row>
[[nodiscard]]
auto map_row(const Row& row)
    -> std::expected<domain::Friendship, domain::RepoError>
{
    const auto id_res {
        shd::FriendshipId::create(row["id"].template as<std::uint64_t>())
    };
    const auto sender {
        shd::UserId::create(row["sender_id"].template as<std::uint64_t>())
    };
    const auto receiver {
        shd::UserId::create(row["receiver_id"].template as<std::uint64_t>())
    };
    const auto status_res {
        domain::Friendship::status_from_string(row["status"].template as<std::string>())
    };
    const auto blocker {
        row["blocker_id"].template as<std::optional<shd::UserId>>()
    };

    if (!id_res || !sender || !receiver || !status_res)
    {
        return std::unexpected(domain::RepoError::CorruptedData);
    }

    return domain::Friendship::restore(*id_res, *sender, *receiver, blocker, *status_res);
}
} // namespace


PgFriendshipRepository::PgFriendshipRepository(
    PgConnectionPool& pool,
    ports::driven::ILogger& logger
)
    : pool_(pool)
    , logger_(logger)
{}

auto PgFriendshipRepository::save(const domain::Friendship& request)
    -> std::expected<shd::FriendshipId, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        if (!request.id())
        {
            const auto res {
                tx.exec(
                    R"(
                        INSERT INTO friendships (sender_id, receiver_id, status)
                        VALUES ($1, $2, $3)
                        RETURNING id
                    )",
                    pqxx::params {
                        request.sender(),
                        request.receiver(),
                        request.status()
                    }
                ).one_row()
            };

            const auto new_id_res { shd::FriendshipId::create(res[0].as<std::uint64_t>()) };
            if (!new_id_res)
            {
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            tx.commit();

            logger_.info(
                "Postgres: Insert new friendship request (friendship_id={}) into friendships",
                *new_id_res
            );
            return *new_id_res;
        }
        else
        {
            const auto res {
                tx.exec(
                    R"(
                        UPDATE friendships
                        SET
                            sender_id = $1,
                            receiver_id = $2,
                            blocker_id = $3,
                            status = $4,
                            updated_at = NOW()
                        WHERE id = $5
                        RETURNING id
                    )",
                    pqxx::params {
                        request.sender(),
                        request.receiver(),
                        request.blocker(),
                        request.status(),
                        *request.id()
                    }
                ).one_row()
            };

            const auto updated_id_res { shd::FriendshipId::create(res[0].as<std::uint64_t>()) };
            if (!updated_id_res)
            {
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            tx.commit();

            logger_.info("Postgres: update friendship (id = {}) in friendships", *updated_id_res);
            return *updated_id_res;
        }
    }
    catch (const pqxx::unique_violation&)
    {
        return std::unexpected(domain::RepoError::AlreadyExists);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in save friendship: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::find_by_id(shd::FriendshipId id) const
    -> std::expected<std::optional<domain::Friendship>, domain::RepoError>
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
                    SELECT
                        id,
                        sender_id,
                        receiver_id,
                        blocker_id,
                        status::text
                    FROM friendships
                    WHERE id = $1
                )",
                pqxx::params{ id }
            ).opt_row()
        };
        if (!row)
        {
            return std::nullopt;
        }

        auto map_row_res { map_row(*row) };
        if (!map_row_res)
        {
            logger_.error("Corrupted friendship row in DB for id={}", id.value());
        }

        return map_row_res;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find by id: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::remove(shd::FriendshipId id)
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
                    DELETE FROM friendships
                    WHERE id = $1
                )",
                pqxx::params { id }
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
        logger_.error("Postgres error in remove friendship by id: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::find_between(
    shd::UserId user1,
    shd::UserId user2
) const
    -> std::expected<std::optional<domain::Friendship>, domain::RepoError>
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
                    SELECT
                        id,
                        sender_id,
                        receiver_id,
                        blocker_id,
                        status::text
                    FROM friendships
                    WHERE (sender_id = $1 AND receiver_id = $2)
                       OR (sender_id = $2 AND receiver_id = $1)
                )",
                pqxx::params{
                    user1,
                    user2
                }
            ).opt_row()
        };
        if (!row)
        {
            return std::nullopt;
        }

        auto map_row_res { map_row(*row) };
        if (!map_row_res)
        {
            logger_.error(
                "Corrupted friendship row in DB for user1_id={}, user2_id={}",
                user1,
                user2
            );
        }

        return map_row_res;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find friendship between users: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::find_all_accepted_for(shd::UserId id) const
    -> std::expected<std::vector<domain::Friendship>, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::read_transaction tx(*(*cx_res));

        const auto rows {
            tx.exec(
                R"(
                    SELECT
                        id,
                        sender_id,
                        receiver_id,
                        blocker_id,
                        status::text
                    FROM friendships
                    WHERE (sender_id = $1 OR receiver_id = $1) AND status = 'accepted'
                )",
                pqxx::params{ id }
            )
        };

        std::vector<domain::Friendship> vec{};
        vec.reserve(rows.size());

        for (const auto& row : rows)
        {
            auto map_row_res { map_row(row) };
            if (!map_row_res)
            {
                logger_.error("Corrupted friendship row in DB for id={}", id);
                return std::unexpected(map_row_res.error());
            }

            vec.push_back(std::move(*map_row_res));
        }

        return vec;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find all accepted for user: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::find_friends_for(shd::UserId id) const
    -> std::expected<std::vector<ports::FriendInfoDto>, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::read_transaction tx(*(*cx_res));

        const auto rows {
            tx.exec(
                R"(
                    SELECT
                        u.id AS user_id,
                        u.login AS login
                    FROM friendships f
                    JOIN users u ON u.id = f.receiver_id
                    WHERE f.sender_id = $1 AND f.status = 'accepted'

                    UNION ALL

                    SELECT
                        u.id AS user_id,
                        u.login AS login
                    FROM friendships f
                    JOIN users u ON u.id = f.sender_id
                    WHERE f.receiver_id = $1 AND f.status = 'accepted'
                )",
                pqxx::params{ id }
            )
        };

        std::vector<ports::FriendInfoDto> vec{};
        vec.reserve(rows.size());

        for (const auto& row : rows)
        {
            const auto friend_id_res { shd::UserId::create(row["user_id"].as<std::uint64_t>()) };
            const auto login_res { domain::Login::create(row["login"].as<std::string>()) };

            if (!friend_id_res || !login_res)
            {
                logger_.error("Corrupted friendship row in DB for id={}", id);
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            vec.emplace_back(*friend_id_res, std::move(*login_res));
        }

        return vec;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find all friends for user: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::find_all_pending_for(shd::UserId id) const
    -> std::expected<std::vector<ports::PendingRequestDto>, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::read_transaction tx(*(*cx_res));

        const auto rows {
            tx.exec(
                R"(
                    SELECT
                        f.id AS friendship_id,
                        u.id AS sender_id,
                        u.login AS sender_login
                    FROM friendships f
                    JOIN users u ON u.id = f.sender_id
                    WHERE f.receiver_id = $1 AND f.status = 'pending'
                )",
                pqxx::params{ id }
            )
        };

        std::vector<ports::PendingRequestDto> vec{};
        vec.reserve(rows.size());

        for (const auto& row : rows)
        {
            const auto friendship_id_res { shd::FriendshipId::create(row["friendship_id"].as<std::uint64_t>()) };
            const auto sender_id_res { shd::UserId::create(row["sender_id"].as<std::uint64_t>()) };
            const auto login_res { domain::Login::create(row["sender_login"].as<std::string>()) };

            if (!friendship_id_res || !sender_id_res || !login_res)
            {
                logger_.error("Corrupted friendship row in DB for id={}", id);
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            vec.emplace_back(*friendship_id_res, *sender_id_res, std::move(*login_res));
        }

        return vec;
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find all pending friendship requests for user: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgFriendshipRepository::create_or_reopen_pending(
    shd::UserId sender_id,
    shd::UserId receiver_id
)
    -> std::expected<shd::FriendshipId, domain::RepoError>
{
    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        const auto existing_row {
            tx.exec(
                R"(
                    SELECT
                        id,
                        status
                    FROM friendships
                    WHERE
                        LEAST(sender_id, receiver_id) = LEAST($1::bigint, $2::bigint)
                        AND GREATEST(sender_id, receiver_id) = GREATEST($1::bigint, $2::bigint)
                    FOR UPDATE
                )",
                pqxx::params { sender_id, receiver_id }
            ).opt_row()
        };

        if (existing_row)
        {
            const auto status { (*existing_row)["status"].as<domain::Friendship::Status>() };
            switch (status)
            {
            case domain::Friendship::Status::Pending:
            case domain::Friendship::Status::Accepted:
            case domain::Friendship::Status::Blocked:
                return std::unexpected(domain::RepoError::AlreadyExists);

            case domain::Friendship::Status::Declined:
            {
                const auto old_id { (*existing_row)["id"].as<shd::FriendshipId>() };

                const auto del_res {
                    tx.exec(
                        R"(
                            DELETE FROM friendships
                            WHERE id = $1
                        )",
                        pqxx::params { old_id }
                    )
                };

                if (del_res.affected_rows() != 1)
                {
                    logger_.error("Failed to delete declined friendship id={}", old_id);
                    return std::unexpected(domain::RepoError::RemoveFailure);
                }
                break;
            }
            }
        }

        const auto ins_row {
            tx.exec(
                R"(
                    INSERT INTO friendships (sender_id, receiver_id, blocker_id, status)
                    VALUES ($1, $2, NULL, 'pending')
                    RETURNING id
                )",
                pqxx::params { sender_id, receiver_id }
            ).one_row()
        };

        const auto new_id { ins_row[0].as<shd::FriendshipId>() };

        tx.commit();

        logger_.info(
            "Postgres: created pending friendship id={} (sender={}, receiver={})",
            new_id.value(),
            sender_id.value(),
            receiver_id.value()
        );
        return new_id;
    }
    catch (const pqxx::unique_violation&)
    {
        return std::unexpected(domain::RepoError::AlreadyExists);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in create_or_reopen_pending: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

} // namespace server::adapters::driven
