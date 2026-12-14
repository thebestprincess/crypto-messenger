#include "get_friends_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

GetFriendsUseCase::GetFriendsUseCase(
    ports::driven::IGetFriends& service
)
    : service_(service)
{}

auto GetFriendsUseCase::execute(const shd::SessionToken& token)
    -> ports::ServerResult<std::vector<ports::FriendInfo>>
{
    return service_.get_friends(token);
}

} // namespace client::app
