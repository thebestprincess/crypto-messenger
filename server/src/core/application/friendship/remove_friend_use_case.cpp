#include "remove_friend_use_case.hpp"
#include "core/domain/friendship/friendship.hpp"
#include "core/domain/shared/errors.hpp"
#include <expected>

namespace server::app
{
RemoveFriendUseCase::RemoveFriendUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::IUserRepository& user_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , user_repo_(user_repo)
    , logger_(logger)
{}

auto RemoveFriendUseCase::execute(
    const ports::driving::TargetUserCommand& cmd
)
    -> std::expected<void, domain::FriendError>
{
    const auto find_target_res { user_repo_.find_by_id(cmd.target_id) };
    if (!find_target_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }
    if (!find_target_res->has_value())
    {
        return std::unexpected(domain::FriendError::NotFound);
    }

    auto find_friendship_res { friendship_repo_.find_between(cmd.caller_id, cmd.target_id) };
    if (!find_friendship_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }

    auto& opt_req { *find_friendship_res };
    if (!opt_req)
    {
        return std::unexpected(domain::FriendError::NotFound);
    }
    switch(opt_req->status())
    {
    case domain::Friendship::Status::Accepted:
        break;
    default:
        return std::unexpected(domain::FriendError::FriendshipInvariantViolation);
    }

    auto remove_res { friendship_repo_.remove(*opt_req->id()) };
    if (!remove_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }
    if (!*remove_res)
    {
        return std::unexpected(domain::FriendError::NotFound);
    }

    return {};
}

} // namespace server::app
