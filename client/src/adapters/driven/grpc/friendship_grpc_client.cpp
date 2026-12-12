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

SendFriendshipRequestGrpc::SendFriendshipRequestGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto SendFriendshipRequestGrpc::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<shd::FriendshipId>
{
    friendship::SendRequest request;
    request.set_target_user_id(target.value());

    auto response { call(stub_, &friendship::FriendshipService::Stub::Send, request, &token) };
    return std::move(response).and_then([](const friendship::SendResponse& result)
    {
        return response_id<shd::FriendshipId>(result.friendship_id());
    });
}

AcceptFriendshipRequestGrpc::AcceptFriendshipRequestGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto AcceptFriendshipRequestGrpc::execute(
    const shd::SessionToken& token,
    shd::FriendshipId id
)
    -> ServerResult<void>
{
    friendship::AcceptRequest request;
    request.set_friendship_id(id.value());
    return completed(call(stub_, &friendship::FriendshipService::Stub::Accept, request, &token));
}

DeclineFriendshipRequestGrpc::DeclineFriendshipRequestGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto DeclineFriendshipRequestGrpc::execute(
    const shd::SessionToken& token,
    shd::FriendshipId id
)
    -> ServerResult<void>
{
    friendship::DeclineRequest request;
    request.set_friendship_id(id.value());
    return completed(call(stub_, &friendship::FriendshipService::Stub::Decline, request, &token));
}

RemoveFriendGrpc::RemoveFriendGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto RemoveFriendGrpc::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<void>
{
    friendship::RemoveFriendRequest request;
    request.set_target_user_id(target.value());
    return completed(call(stub_, &friendship::FriendshipService::Stub::RemoveFriend, request, &token));
}

UnblockFriendGrpc::UnblockFriendGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto UnblockFriendGrpc::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ServerResult<void>
{
    friendship::UnblockFriendRequest request;
    request.set_target_user_id(target.value());
    return completed(call(stub_, &friendship::FriendshipService::Stub::UnblockFriend, request, &token));
}

GetFriendsGrpc::GetFriendsGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto GetFriendsGrpc::execute(const shd::SessionToken& token)
    -> ServerResult<std::vector<ports::FriendInfo>>
{
    const auto response {
        call(stub_, &friendship::FriendshipService::Stub::GetFriendList, friendship::GetFriendListRequest{}, &token)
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

GetPendingRequestsGrpc::GetPendingRequestsGrpc(
    friendship::FriendshipService::Stub& stub
)
    : stub_(stub)
{}

auto GetPendingRequestsGrpc::execute(const shd::SessionToken& token)
    -> ServerResult<std::vector<ports::PendingRequest>>
{
    const auto response {
        call(stub_, &friendship::FriendshipService::Stub::GetPendingList, friendship::GetPendingListRequest{}, &token)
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
