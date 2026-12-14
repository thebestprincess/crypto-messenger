#include "decline_request_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

DeclineFriendshipRequestUseCase::DeclineFriendshipRequestUseCase(
    ports::driven::IDeclineFriendshipRequest& service
)
    : service_(service)
{}

auto DeclineFriendshipRequestUseCase::execute(
    const shd::SessionToken& token,
    shd::FriendshipId friendship
)
    -> ports::ServerResult<void>
{
    return service_.decline_request(token, friendship);
}

} // namespace client::app
