#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP

#include "core/ports/driven/friendship_service.hpp"
#include "friendship.grpc.pb.h"

#include <grpcpp/channel.h>

#include <chrono>
#include <memory>
#include <vector>

namespace client::adapters::driven
{

class FriendshipGrpcClient final
    : public ports::driven::ISendFriendshipRequest
    , public ports::driven::IAcceptFriendshipRequest
    , public ports::driven::IDeclineFriendshipRequest
    , public ports::driven::IRemoveFriend
    , public ports::driven::IUnblockFriend
    , public ports::driven::IGetFriends
    , public ports::driven::IGetPendingRequests
{
public:
    explicit FriendshipGrpcClient(
        const std::shared_ptr<grpc::Channel>& channel,
        std::chrono::milliseconds timeout
    );

    [[nodiscard]]
    auto send_request(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<shd::FriendshipId> override;

    [[nodiscard]]
    auto accept_request(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

    [[nodiscard]]
    auto decline_request(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

    [[nodiscard]]
    auto remove_friend(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

    [[nodiscard]]
    auto unblock_friend(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

    [[nodiscard]] auto get_friends(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::FriendInfo>> override;

    [[nodiscard]] auto get_pending_requests(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::PendingRequest>> override;

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<messenger::friendship::FriendshipService::Stub> stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_FRIENDSHIP_GRPC_CLIENT_HPP
