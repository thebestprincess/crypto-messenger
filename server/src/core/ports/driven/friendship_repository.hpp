#ifndef SERVER_PORTS_DRIVEN_FRIENDSHIP_REPOSITORY_HPP
#define SERVER_PORTS_DRIVEN_FRIENDSHIP_REPOSITORY_HPP

#include "core/domain/friendship/friendship.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/dto/friendship_dtos.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <vector>

namespace server::ports::driven
{

class IFriendshipRepository
{
public:
    virtual ~IFriendshipRepository() = default;

    virtual auto save(const domain::Friendship& request)
        -> std::expected<shd::FriendshipId, domain::RepoError> = 0;

    virtual auto find_by_id(shd::FriendshipId id) const
        -> std::expected<std::optional<domain::Friendship>, domain::RepoError> = 0;

    virtual auto remove(shd::FriendshipId id)
        -> std::expected<bool, domain::RepoError> = 0;

    virtual auto find_between(
        shd::UserId user1,
        shd::UserId user2
    ) const -> std::expected<std::optional<domain::Friendship>, domain::RepoError> = 0;

    virtual auto find_all_accepted_for(shd::UserId id) const
        -> std::expected<std::vector<domain::Friendship>, domain::RepoError> = 0;

    virtual auto find_friends_for(shd::UserId id) const
        -> std::expected<std::vector<FriendInfoDto>, domain::RepoError> = 0;

    virtual auto find_all_pending_for(shd::UserId id) const
        -> std::expected<std::vector<PendingRequestDto>, domain::RepoError> = 0;

    virtual auto create_or_reopen_pending(
        shd::UserId sender_id,
        shd::UserId receiver_id
    ) -> std::expected<shd::FriendshipId, domain::RepoError> = 0;
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_FRIENDSHIP_REPOSITORY_HPP
