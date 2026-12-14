#include "send_request_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

SendFriendshipRequestUseCase::SendFriendshipRequestUseCase(
    ports::driven::ISendFriendshipRequest& service
)
    : service_(service)
{}

auto SendFriendshipRequestUseCase::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ports::ServerResult<shd::FriendshipId>
{
    return service_.send_request(token, target);
}

} // namespace client::app
