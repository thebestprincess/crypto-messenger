#include "unblock_friend_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

UnblockFriendUseCase::UnblockFriendUseCase(
    ports::driven::IUnblockFriend& service
)
    : service_(service)
{}

auto UnblockFriendUseCase::execute(
    const shd::SessionToken& token,
    shd::UserId target
)
    -> ports::ServerResult<void>
{
    return service_.unblock_friend(token, target);
}

} // namespace client::app
