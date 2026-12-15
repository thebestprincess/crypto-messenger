#include "friendship_grpc_client.hpp"

#include "grpc_request.hpp"

#include <unordered_set>

namespace client::adapters::driven
{
namespace
{
namespace friendship = ::messenger::friendship;

using ports::ServerResult;
using detail::call;
using detail::response_id;
using detail::completed;
using domain::ServerError;
using domain::ServerErrorKind;

} // namespace

FriendshipGrpcClient::FriendshipGrpcClient(
    const std::shared_ptr<grpc::Channel>& channel,
    std::chrono::milliseconds timeout
)
    : timeout_(timeout)
    , stub_(friendship::FriendshipService::NewStub(channel))
{}

auto FriendshipGrpcClient::send_request(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<shd::FriendshipId>
{
    friendship::SendRequest request;
    request.set_target_user_id(target.value());

    auto response { call(timeout_, *stub_, &friendship::FriendshipService::Stub::Send, request, &token) };
    return std::move(response).and_then([](const friendship::SendResponse& result)
    {
        return response_id<shd::FriendshipId>(result.friendship_id());
    });
}

auto FriendshipGrpcClient::accept_request(
    const shd::SessionToken& token,
    shd::FriendshipId id
)
    -> ServerResult<void>
{
    friendship::AcceptRequest request;
    request.set_friendship_id(id.value());
    return completed(call(timeout_, *stub_, &friendship::FriendshipService::Stub::Accept, request, &token));
}

auto FriendshipGrpcClient::decline_request(
    const shd::SessionToken& token,
    shd::FriendshipId id
)
    -> ServerResult<void>
{
    friendship::DeclineRequest request;
    request.set_friendship_id(id.value());
    return completed(call(timeout_, *stub_, &friendship::FriendshipService::Stub::Decline, request, &token));
}

auto FriendshipGrpcClient::remove_friend(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<void>
{
    friendship::RemoveFriendRequest request;
    request.set_target_user_id(target.value());
    return completed(call(timeout_, *stub_, &friendship::FriendshipService::Stub::RemoveFriend, request, &token));
}

auto FriendshipGrpcClient::unblock_friend(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<void>
{
    friendship::UnblockFriendRequest request;
    request.set_target_user_id(target.value());
    return completed(call(timeout_, *stub_, &friendship::FriendshipService::Stub::UnblockFriend, request, &token));
}

auto FriendshipGrpcClient::get_friends(const shd::SessionToken& token)
    -> ServerResult<std::vector<ports::FriendInfo>>
{
    const auto response {
        call(timeout_, *stub_, &friendship::FriendshipService::Stub::GetFriendList, friendship::GetFriendListRequest{}, &token)
    };
    if (!response)
    {
        return std::unexpected(response.error());
    }

    std::vector<ports::FriendInfo> friends;
    std::unordered_set<shd::UserId> ids;
    for (const auto& item : response->friends())
    {
        const auto id { response_id<shd::UserId>(item.user_id()) };
        if (!id)
        {
            return std::unexpected(id.error());
        }
        if (item.login().empty() || !ids.insert(*id).second)
        {
            return std::unexpected(ServerError{ServerErrorKind::InvalidResponse, "Invalid entry in friend list"});
        }
        friends.push_back({*id, item.login()});
    }
    return friends;
}

auto FriendshipGrpcClient::get_pending_requests(const shd::SessionToken& token)
    -> ServerResult<std::vector<ports::PendingRequest>>
{
    const auto response {
        call(timeout_, *stub_, &friendship::FriendshipService::Stub::GetPendingList, friendship::GetPendingListRequest{}, &token)
    };
    if (!response)
    {
        return std::unexpected(response.error());
    }

    std::vector<ports::PendingRequest> requests;
    std::unordered_set<shd::FriendshipId> ids;
    for (const auto& item : response->requests())
    {
        const auto id { response_id<shd::FriendshipId>(item.friendship_id()) };
        const auto sender { response_id<shd::UserId>(item.sender_id()) };
        if (!id || !sender)
        {
            return std::unexpected(id ? sender.error() : id.error());
        }
        if (item.sender_login().empty() || !ids.insert(*id).second)
        {
            return std::unexpected(ServerError{ServerErrorKind::InvalidResponse, "Invalid entry in pending requests"});
        }
        requests.push_back({*id, *sender, item.sender_login()});
    }
    return requests;
}

} // namespace client::adapters::driven
