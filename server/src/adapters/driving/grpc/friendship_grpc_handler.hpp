#ifndef SERVER_ADAPTERS_DRIVING_FRIENDSHIP_GRPC_HANDLER_HPP
#define SERVER_ADAPTERS_DRIVING_FRIENDSHIP_GRPC_HANDLER_HPP

#include "core/ports/driven/token_service.hpp"
#include "core/ports/driving/friendship_service.hpp"

#include "friendship.grpc.pb.h"
#include "friendship.pb.h"
#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

class FriendshipGrpcHandler : public messenger::friendship::FriendshipService::Service
{
public:
    FriendshipGrpcHandler(
        ports::driven::ISessionTokenService& token_service_,
        ports::driving::IGetFriends& get_friends_uc,
        ports::driving::IRemoveFriend& remove_friend_uc,
        ports::driving::IUnblockFriend& unblock_friend_uc,
        ports::driving::ISendFriendshipRequest& send_request_uc,
        ports::driving::IAcceptFriendshipRequest& accept_request_uc,
        ports::driving::IDeclineFriendshipRequest& decline_request_uc,
        ports::driving::IGetPendingRequests& get_pending_requests_uc
    );

    auto SendRequest(
        grpc::ServerContext* context,
        const messenger::friendship::SendRequestMsg* request,
        messenger::friendship::SendRequestResp* response
    ) -> grpc::Status override;

    auto AcceptRequest(
        grpc::ServerContext* context,
        const messenger::friendship::RequestIdMsg* request,
        messenger::friendship::EmptyResp* response
    ) -> grpc::Status override;

    auto DeclineRequest(
        grpc::ServerContext* context,
        const messenger::friendship::RequestIdMsg* request,
        messenger::friendship::EmptyResp* response
    ) -> grpc::Status override;

    auto RemoveFriend(
        grpc::ServerContext* context,
        const messenger::friendship::TargetUserMsg* request,
        messenger::friendship::EmptyResp* response
    ) -> grpc::Status override;

    auto UnblockFriend(
        grpc::ServerContext* context,
        const messenger::friendship::TargetUserMsg* request,
        messenger::friendship::EmptyResp* response
    ) -> grpc::Status override;

    auto GetFriends(
        grpc::ServerContext* context,
        const messenger::friendship::EmptyMsg* request,
        messenger::friendship::FriendListResp* response
    ) -> grpc::Status override;

    auto GetPendingRequests(
        grpc::ServerContext* context,
        const messenger::friendship::EmptyMsg* request,
        messenger::friendship::PendingListResp* response
    ) -> grpc::Status override;

private:
    ports::driven::ISessionTokenService& token_service_;
    ports::driving::IGetFriends& get_friends_uc_;
    ports::driving::IRemoveFriend& remove_friend_uc_;
    ports::driving::IUnblockFriend& unblock_friend_uc_;
    ports::driving::ISendFriendshipRequest& send_req_uc_;
    ports::driving::IAcceptFriendshipRequest& accept_req_uc_;
    ports::driving::IDeclineFriendshipRequest& decline_req_uc_;
    ports::driving::IGetPendingRequests& get_pending_reqs_uc_;
};

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_FRIENDSHIP_GRPC_HANDLER_HPP
