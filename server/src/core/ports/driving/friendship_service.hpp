#ifndef SERVER_PORTS_DRIVING_FRIENDSHIP_SERVICE_HPP
#define SERVER_PORTS_DRIVING_FRIENDSHIP_SERVICE_HPP

#include "core/domain/shared/errors.hpp"
#include "core/ports/dto/friendship_dtos.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <vector>

namespace server::ports::driving
{

struct SendRequestCommand
{
    shd::UserId caller_id;
    shd::UserId target_id;
};

class ISendFriendshipRequest
{
public:
    virtual ~ISendFriendshipRequest() = default;
    virtual auto execute(const SendRequestCommand& cmd)
        -> std::expected<shd::FriendshipId, domain::FriendError> = 0;
};


struct RespondRequestCommand
{
    shd::UserId caller_id;
    shd::FriendshipId friendship_id;
};

class IAcceptFriendshipRequest
{
public:
    virtual ~IAcceptFriendshipRequest() = default;
    virtual auto execute(const RespondRequestCommand& cmd)
        -> std::expected<void, domain::FriendError> = 0;
};


class IDeclineFriendshipRequest
{
public:
    virtual ~IDeclineFriendshipRequest() = default;
    virtual auto execute(const RespondRequestCommand& cmd)
        -> std::expected<void, domain::FriendError> = 0;
};


struct TargetUserCommand
{
    shd::UserId caller_id;
    shd::UserId target_id;
};

class IRemoveFriend
{
public:
    virtual ~IRemoveFriend() = default;
    virtual auto execute(const TargetUserCommand& cmd)
        -> std::expected<void, domain::FriendError> = 0;
};

class IUnblockFriend
{
public:
    virtual ~IUnblockFriend() = default;
    virtual auto execute(const TargetUserCommand& cmd)
        -> std::expected<void, domain::FriendError> = 0;
};

struct FriendListCommand
{
    std::vector<FriendInfoDto> friend_list;
};

class IGetFriends
{
public:
    virtual ~IGetFriends() = default;
    virtual auto execute(shd::UserId caller)
        -> std::expected<FriendListCommand, domain::FriendError> = 0;
};

struct PendingRequestsListCommand
{
    std::vector<PendingRequestDto> pending_req_list;
};

class IGetPendingRequests
{
public:
    virtual ~IGetPendingRequests() = default;
    virtual auto execute(shd::UserId caller)
        -> std::expected<PendingRequestsListCommand, domain::FriendError> = 0;
};

} // namespace server::ports::driving

#endif // SERVER_PORTS_DRIVING_FRIENDSHIP_SERVICE_HPP
