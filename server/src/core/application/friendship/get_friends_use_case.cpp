#include "get_friends_use_case.hpp"

#include "core/domain/shared/errors.hpp"
#include "core/ports/driving/friendship_service.hpp"
#include "shared/ids.hpp"
#include <expected>

namespace server::app
{

GetFriendsUseCase::GetFriendsUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , logger_(logger)
{}

auto GetFriendsUseCase::execute(
    shd::UserId caller
)
    -> std::expected<ports::driving::FriendListCommand, domain::FriendError>
{
    auto find_friends_res { friendship_repo_.find_friends_for(caller) };
    if (!find_friends_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }

    return ports::driving::FriendListCommand{ std::move(*find_friends_res) };
}

} // namespace server::app
