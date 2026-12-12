#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP

#include "core/ports/driving/friendship_service.hpp"
#include "friendship.grpc.pb.h"

#include <vector>

namespace client::adapters::driven
{

class SendFriendshipRequestGrpc final : public ports::driving::ISendFriendshipRequest
{
public:
    explicit SendFriendshipRequestGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<shd::FriendshipId> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class AcceptFriendshipRequestGrpc final : public ports::driving::IAcceptFriendshipRequest
{
public:
    explicit AcceptFriendshipRequestGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class DeclineFriendshipRequestGrpc final : public ports::driving::IDeclineFriendshipRequest
{
public:
    explicit DeclineFriendshipRequestGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class RemoveFriendGrpc final : public ports::driving::IRemoveFriend
{
public:
    explicit RemoveFriendGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class UnblockFriendGrpc final : public ports::driving::IUnblockFriend
{
public:
    explicit UnblockFriendGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class GetFriendsGrpc final : public ports::driving::IGetFriends
{
public:
    explicit GetFriendsGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]] auto execute(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::FriendInfo>> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

class GetPendingRequestsGrpc final : public ports::driving::IGetPendingRequests
{
public:
    explicit GetPendingRequestsGrpc(messenger::friendship::FriendshipService::Stub& stub);

    [[nodiscard]] auto execute(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::PendingRequest>> override;

private:
    messenger::friendship::FriendshipService::Stub& stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP
