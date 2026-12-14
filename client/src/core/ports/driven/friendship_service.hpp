#ifndef CLIENT_CORE_PORTS_DRIVEN_FRIENDSHIP_SERVICE_HPP
#define CLIENT_CORE_PORTS_DRIVEN_FRIENDSHIP_SERVICE_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <vector>

namespace client::ports::driven
{

class ISendFriendshipRequest
{
public:
    virtual ~ISendFriendshipRequest() = default;

    [[nodiscard]]
    virtual auto send_request(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ServerResult<shd::FriendshipId> = 0;
};

class IAcceptFriendshipRequest
{
public:
    virtual ~IAcceptFriendshipRequest() = default;

    [[nodiscard]]
    virtual auto accept_request(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ServerResult<void> = 0;
};

class IDeclineFriendshipRequest
{
public:
    virtual ~IDeclineFriendshipRequest() = default;

    [[nodiscard]]
    virtual auto decline_request(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ServerResult<void> = 0;
};

class IRemoveFriend
{
public:
    virtual ~IRemoveFriend() = default;

    [[nodiscard]]
    virtual auto remove_friend(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ServerResult<void> = 0;
};

class IUnblockFriend
{
public:
    virtual ~IUnblockFriend() = default;

    [[nodiscard]]
    virtual auto unblock_friend(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ServerResult<void> = 0;
};

class IGetFriends
{
public:
    virtual ~IGetFriends() = default;

    [[nodiscard]] virtual auto get_friends(const shd::SessionToken& token)
        -> ServerResult<std::vector<FriendInfo>> = 0;
};

class IGetPendingRequests
{
public:
    virtual ~IGetPendingRequests() = default;

    [[nodiscard]] virtual auto get_pending_requests(const shd::SessionToken& token)
        -> ServerResult<std::vector<PendingRequest>> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_CORE_PORTS_DRIVEN_FRIENDSHIP_SERVICE_HPP
