#include "accept_request_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

AcceptFriendshipRequestUseCase::AcceptFriendshipRequestUseCase(
    ports::driven::IAcceptFriendshipRequest& service
)
    : service_(service)
{}

auto AcceptFriendshipRequestUseCase::execute(
    const shd::SessionToken& token,
    shd::FriendshipId friendship
)
    -> ports::ServerResult<void>
{
    return service_.accept_request(token, friendship);
}

} // namespace client::app
