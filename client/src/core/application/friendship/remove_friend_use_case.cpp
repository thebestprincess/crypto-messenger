#include "remove_friend_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

RemoveFriendUseCase::RemoveFriendUseCase(
    ports::driven::IRemoveFriend& service
)
    : service_(service)
{}

auto RemoveFriendUseCase::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ports::ServerResult<void>
{
    return service_.remove_friend(token, target);
}

} // namespace client::app
