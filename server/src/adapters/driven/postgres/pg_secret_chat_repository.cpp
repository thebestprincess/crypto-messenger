#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "core/domain/secret_chat/secret_chat.hpp"
#include "core/domain/secret_chat/secret_chat_member.hpp"
#include "core/domain/shared/errors.hpp"
#include "pg_secret_chat_repository.hpp"
#include "pqxx_traits.hpp"
#include "shared/chat_config.hpp"
#include "shared/dh_public_key.hpp"
#include "shared/ids.hpp"

#include <exception>
#include <expected>

namespace server::adapters::driven
{
PgSecretChatRepository::PgSecretChatRepository(
    ports::driven::ILogger& logger,
    PgConnectionPool& pool
)
    : pool_(pool)
    , logger_(logger)
{}


auto PgSecretChatRepository::save(const domain::SecretChat& chat)
    -> std::expected<shd::ChatId, domain::RepoError>
{
    if (chat.id())
    {
        return std::unexpected(domain::RepoError::SaveFailure);
    }

    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        const auto& config { chat.config() };
        const auto chat_res {
            tx.exec(
                R"(
                    INSERT INTO secret_chats (name, creator_id, algorithm, cipher_mode, padding_mode)
                    VALUES ($1, $2, $3, $4, $5)
                    RETURNING id
                )",
                pqxx::params {
                    chat.name(),
                    chat.creator(),
                    config.algorithm(),
                    config.mode(),
                    config.pad()
                }
            ).one_row()
        };

        const auto new_id_res { shd::ChatId::create(chat_res[0].as<std::uint64_t>()) };
        if (!new_id_res)
        {
            return std::unexpected(domain::RepoError::CorruptedData);
        }

        for (const auto& member : chat.members())
        {
            const auto member_res {
                tx.exec(
                    R"(
                        INSERT INTO secret_chat_members (chat_id, user_id, role)
                        VALUES ($1, $2, $3)
                    )",
                    pqxx::params {
                        *new_id_res,
                        member.id(),
                        member.role(),
                    }
                )
            };

            if (member_res.affected_rows() != 1)
            {
                return std::unexpected(domain::RepoError::SaveFailure);
            }
        }

        tx.commit();

        logger_.info(
            "Postgres: Secret chat (id={}) and its participants have been successfully saved.",
            *new_id_res
        );
        return *new_id_res;
    }
    catch (const pqxx::unique_violation&)
    {
        return std::unexpected(domain::RepoError::AlreadyExists);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in save secret chat: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgSecretChatRepository::find_by_id(shd::ChatId id) const
    -> std::expected<std::optional<domain::SecretChat>, domain::RepoError>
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
                        c.id AS chat_id,
                        c.name AS chat_name,
                        c.creator_id AS creator,
                        c.state AS chat_state,
                        c.algorithm AS algo,
                        c.cipher_mode AS mode,
                        c.padding_mode AS pad,
                        m.user_id AS member_id,
                        m.role AS member_role,
                        m.dh_public_key AS member_key
                    FROM secret_chats c
                    JOIN secret_chat_members m ON m.chat_id = c.id
                    WHERE c.id = $1
                )",
                pqxx::params { id }
            )
        };
        if (!rows.size())
        {
            return std::nullopt;
        }

        std::vector<domain::SecretChatMember> members;
        members.reserve(rows.size());

        for (const auto& row : rows)
        {
            shd::UserId id { row["member_id"].as<shd::UserId>() };
            auto role { row["member_role"].as<domain::SecretChatMember::Role>() };

            auto& member { members.emplace_back(domain::SecretChatMember::create(id, role)) };

            const auto field = row["member_key"];
            if (!field.is_null())
            {
                member.set_key(field.as<shd::DhPublicKey>());
            }
        }

        const auto& row { rows[0] };
        auto config_res { shd::ChatConfig::create(
            row["algo"].as<shd::Algorithm>(),
            row["mode"].as<shd::Mode>(),
            row["pad"].as<shd::Padding>()
        )};
        if (!config_res)
        {
            return std::unexpected(domain::RepoError::CorruptedData);
        }

        auto chat_res { domain::SecretChat::restore(
            row["chat_id"].as<shd::ChatId>(),
            row["chat_name"].as<std::string>(),
            row["creator"].as<shd::UserId>(),
            row["chat_state"].as<domain::SecretChat::State>(),
            *config_res,
            std::move(members)
        )};
        if (!chat_res)
        {
            return std::unexpected(domain::RepoError::CorruptedData);
        }

        logger_.info(
            "Postgres: Secret chat (id={}) and its participants have been successfully found.",
            id
        );
        return std::move(*chat_res);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Postgres error in find secret chat by ChatId: {}", ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgSecretChatRepository::update(
    const domain::SecretChat& chat,
    domain::SecretChat::State expected_state
)
    -> std::expected<void, domain::RepoError>
{
    const auto id { chat.id() };
    if (!id || expected_state == chat.state())
    {
        return std::unexpected(domain::RepoError::SaveFailure);
    }

    try
    {
        auto cx_res { pool_.acquire() };
        if (!cx_res)
        {
            return std::unexpected(domain::RepoError::ConnectionPoolFailure);
        }

        pqxx::work tx(*(*cx_res));

        const auto chat_update {
            tx.exec(
                R"(
                    UPDATE secret_chats
                    SET state = $1, updated_at = NOW()
                    WHERE id = $2 AND state = $3
                )",
                pqxx::params {
                    chat.state(),
                    *id,
                    expected_state
                }
            )
        };

        if (chat_update.affected_rows() == 0)
        {
            return std::unexpected(domain::RepoError::Conflict);
        }

        for (const auto& member : chat.members())
        {
            const auto& key { member.public_key() };
            if (!key)
            {
                continue;
            }

            const auto member_update {
                tx.exec(
                    R"(
                        UPDATE secret_chat_members
                        SET dh_public_key = $1
                        WHERE chat_id = $2 AND user_id = $3
                    )",
                    pqxx::params { *key, *id, member.id() }
                )
            };

            if (member_update.affected_rows() != 1)
            {
                return std::unexpected(domain::RepoError::SaveFailure);
            }
        }

        tx.commit();
        logger_.info(
            "Transition has successfuly saved for secret chat id={}",
            id->value()
        );
        return {};
    }
    catch (const std::exception& ex)
    {
        logger_.error(
            "Failed to save transition for secret chat id={}: {}",
            id->value(),
            ex.what()
        );
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

auto PgSecretChatRepository::find_summaries_for(shd::UserId caller) const
    -> std::expected<std::vector<ports::ChatSummaryDto>, domain::RepoError>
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
                    SELECT c.id AS chat_id,
                           peer.user_id AS peer_id,
                           c.name AS chat_name,
                           c.state AS chat_state,
                           c.algorithm AS algo,
                           c.cipher_mode AS mode,
                           c.padding_mode AS pad
                    FROM secret_chat_members AS me
                    JOIN secret_chats AS c ON c.id = me.chat_id
                    JOIN secret_chat_members AS peer
                      ON peer.chat_id = c.id AND peer.user_id <> me.user_id
                    WHERE me.user_id = $1
                    ORDER BY c.updated_at DESC, c.id DESC
                )",
                pqxx::params { caller }
            )
        };

        std::vector<ports::ChatSummaryDto> summaries;
        summaries.reserve(rows.size());

        for (const auto& row : rows)
        {
            auto config { shd::ChatConfig::create(
                row["algo"].as<shd::Algorithm>(),
                row["mode"].as<shd::Mode>(),
                row["pad"].as<shd::Padding>()
            )};
            if (!config)
            {
                logger_.error("Invalid chat config in list for user id={}", caller.value());
                return std::unexpected(domain::RepoError::CorruptedData);
            }

            summaries.push_back(ports::ChatSummaryDto {
                .chat_id = row["chat_id"].as<shd::ChatId>(),
                .peer_id = row["peer_id"].as<shd::UserId>(),
                .name = row["chat_name"].as<std::string>(),
                .state = row["chat_state"].as<domain::SecretChat::State>(),
                .config = *config
            });
        }

        return summaries;
    }
    catch (const pqxx::conversion_error& ex)
    {
        logger_.error("Invalid secret chat data for user id={}: {}", caller.value(), ex.what());
        return std::unexpected(domain::RepoError::CorruptedData);
    }
    catch (const std::exception& ex)
    {
        logger_.error("Failed to load secret chats for user id={}: {}", caller.value(), ex.what());
        return std::unexpected(domain::RepoError::DatabaseUnavailable);
    }
}

} // namespace server::adaptesr::driven
