#ifndef SERVER_ADAPTERS_DRIVEN_PG_SECRET_CHAT_REPOSITORY_HPP
#define SERVER_ADAPTERS_DRIVEN_PG_SECRET_CHAT_REPOSITORY_HPP

#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "shared/ids.hpp"

namespace server::adapters::driven
{

class PgSecretChatRepository final : public ports::driven::ISecretChatRepository
{
public:
    PgSecretChatRepository(
        ports::driven::ILogger& logger,
        PgConnectionPool& pool
    );

    [[nodiscard]]
    auto save(const domain::SecretChat& chat)
        -> std::expected<shd::ChatId, domain::RepoError> override;

    [[nodiscard]]
    auto find_by_id(shd::ChatId id) const
        -> std::expected<std::optional<domain::SecretChat>, domain::RepoError> override;

    [[nodiscard]]
    auto update(
        const domain::SecretChat& chat,
        domain::SecretChat::State expected_state
    ) -> std::expected<void, domain::RepoError> override;

    [[nodiscard]]
    auto find_summaries_for(shd::UserId caller) const
        -> std::expected<std::vector<ports::ChatSummaryDto>, domain::RepoError> override;
private:
    PgConnectionPool& pool_;
    ports::driven::ILogger& logger_;

};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_PG_SECRET_CHAT_REPOSITORY_HPP
