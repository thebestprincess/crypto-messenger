#ifndef SERVER_ADAPTERS_DRIVEN_PG_FRIENDSHIP_REPOSITORY_HPP
#define SERVER_ADAPTERS_DRIVEN_PG_FRIENDSHIP_REPOSITORY_HPP

#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "core/domain/friendship/friendship.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/dto/friendship_dtos.hpp"
#include "shared/ids.hpp"

namespace server::adapters::driven
{

class PgFriendshipRepository final : public ports::driven::IFriendshipRepository
{
    PgConnectionPool& pool_;
    ports::driven::ILogger& logger_;

public:
    PgFriendshipRepository(
        PgConnectionPool& pool,
        ports::driven::ILogger& logger
    );

    auto save(const domain::Friendship& request)
        -> std::expected<shd::FriendshipId, domain::RepoError> override;

    auto find_by_id(shd::FriendshipId id) const
        -> std::expected<std::optional<domain::Friendship>, domain::RepoError> override;

    auto remove(shd::FriendshipId id)
        -> std::expected<bool, domain::RepoError> override;

    auto find_between(
        shd::UserId user1,
        shd::UserId user2
    ) const -> std::expected<std::optional<domain::Friendship>, domain::RepoError> override;

    auto find_all_accepted_for(shd::UserId id) const
        -> std::expected<std::vector<domain::Friendship>, domain::RepoError> override;

    auto find_friends_for(shd::UserId id) const
        -> std::expected<std::vector<ports::FriendInfoDto>, domain::RepoError> override;

    auto find_all_pending_for(shd::UserId id) const
        -> std::expected<std::vector<ports::PendingRequestDto>, domain::RepoError> override;

    auto create_or_reopen_pending(
        shd::UserId sender_id,
        shd::UserId receiver_id
    ) -> std::expected<shd::FriendshipId, domain::RepoError> override;
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_PG_FRIENDSHIP_REPOSITORY_HPP
