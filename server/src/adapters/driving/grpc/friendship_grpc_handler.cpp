#include "friendship_grpc_handler.hpp"
#include "adapters/driving/grpc/error_mapper.hpp"
#include "adapters/driving/grpc/grpc_auth.hpp"
#include "core/ports/driving/friendship_service.hpp"
#include "friendship.pb.h"
#include "shared/ids.hpp"

#include <grpcpp/support/status.h>

#include <expected>

namespace server::adapters::driving
{

FriendshipGrpcHandler::FriendshipGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driving::IGetFriends& get_friends_uc,
    ports::driving::IRemoveFriend& remove_friend_uc,
    ports::driving::IUnblockFriend& unblock_friend_uc,
    ports::driving::ISendFriendshipRequest& send_request_uc,
    ports::driving::IAcceptFriendshipRequest& accept_request_uc,
    ports::driving::IDeclineFriendshipRequest& decline_request_uc,
    ports::driving::IGetPendingRequests& get_pending_requests_uc
)
    : token_service_(token_service)
    , get_friends_uc_(get_friends_uc)
    , remove_friend_uc_(remove_friend_uc)
    , unblock_friend_uc_(unblock_friend_uc)
    , send_req_uc_(send_request_uc)
    , accept_req_uc_(accept_request_uc)
    , decline_req_uc_(decline_request_uc)
    , get_pending_reqs_uc_(get_pending_requests_uc)
{}

auto FriendshipGrpcHandler::Send(
    grpc::ServerContext* ctx,
    const messenger::friendship::SendRequest* req,
    messenger::friendship::SendResponse* resp
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto target_id_res { shd::UserId::create(req->target_user_id()) };
    if (!target_id_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid user_id");
    }

    const auto res { send_req_uc_.execute({ *caller_id_res, *target_id_res }) };
    if (!res)
    {
        return to_grpc_status(res.error());
    }

    resp->set_friendship_id(res->value());
    return grpc::Status::OK;
}

auto FriendshipGrpcHandler::Accept(
    grpc::ServerContext* ctx,
    const messenger::friendship::AcceptRequest* req,
    messenger::friendship::AcceptResponse* /* resp */
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto friendship_id_res { shd::FriendshipId::create(req->friendship_id()) };
    if (!friendship_id_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid friendship_id");
    }

    const auto res { accept_req_uc_.execute({ *caller_id_res, *friendship_id_res }) };
    if (!res)
    {
        return to_grpc_status(res.error());
    }

    return grpc::Status::OK;
}

auto FriendshipGrpcHandler::Decline(
    grpc::ServerContext* ctx,
    const messenger::friendship::DeclineRequest* req,
    messenger::friendship::DeclineResponse* /* resp */
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
        if (!caller_id_res)
        {
            return caller_id_res.error();
        }

        const auto friendship_id_res { shd::FriendshipId::create(req->friendship_id()) };
        if (!friendship_id_res)
        {
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid friendship_id");
        }

        const auto res { decline_req_uc_.execute({ *caller_id_res, *friendship_id_res }) };
        if (!res)
        {
            return to_grpc_status(res.error());
        }

        return grpc::Status::OK;
}

auto FriendshipGrpcHandler::RemoveFriend(
    grpc::ServerContext* ctx,
    const messenger::friendship::RemoveFriendRequest* req,
    messenger::friendship::RemoveFriendResponse* /* resp */
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto target_id_res { shd::UserId::create(req->target_user_id()) };
    if (!target_id_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid user_id");
    }

    const auto res { remove_friend_uc_.execute({ *caller_id_res, *target_id_res }) };
    if (!res)
    {
        return to_grpc_status(res.error());
    }

    return grpc::Status::OK;
}

auto FriendshipGrpcHandler::UnblockFriend(
    grpc::ServerContext* ctx,
    const messenger::friendship::UnblockFriendRequest* req,
    messenger::friendship::UnblockFriendResponse* /* resp */
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto target_id_res { shd::UserId::create(req->target_user_id()) };
    if (!target_id_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid user_id");
    }

    const auto res { unblock_friend_uc_.execute({ *caller_id_res, *target_id_res }) };
    if (!res)
    {
        return to_grpc_status(res.error());
    }

    return grpc::Status::OK;
}

auto FriendshipGrpcHandler::GetFriendList(
    grpc::ServerContext* ctx,
    const messenger::friendship::GetFriendListRequest* /* req */,
    messenger::friendship::GetFriendListResponse* resp
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto friends_res { get_friends_uc_.execute(*caller_id_res) };
    if (!friends_res)
    {
        return to_grpc_status(friends_res.error());
    }

    resp->mutable_friends()->Reserve(static_cast<int>(friends_res->friend_list.size()));

    for (const auto& dto : friends_res->friend_list)
    {
        auto* friend_info { resp->add_friends() };

        friend_info->set_user_id(dto.user_id.value());
        friend_info->set_login(dto.login.login());
    }

    return grpc::Status::OK;
}

auto FriendshipGrpcHandler::GetPendingList(
    grpc::ServerContext* ctx,
    const messenger::friendship::GetPendingListRequest* /* req */,
    messenger::friendship::GetPendingListResponse* resp
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto pendings_res { get_pending_reqs_uc_.execute(*caller_id_res) };
    if (!pendings_res)
    {
        return to_grpc_status(pendings_res.error());
    }

    resp->mutable_requests()->Reserve(static_cast<int>(pendings_res->pending_req_list.size()));

    for (const auto& dto : pendings_res->pending_req_list)
    {
        auto* request_info { resp->add_requests() };

        request_info->set_friendship_id(dto.friendship_id.value());
        request_info->set_sender_id(dto.sender_id.value());
        request_info->set_sender_login(dto.sender_login.login());
    }

    return grpc::Status::OK;
}

} // namespace server::adapters::driving
