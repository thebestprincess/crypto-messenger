#include "send_request_use_case.hpp"

#include "core/domain/friendship/friendship.hpp"
#include "core/domain/shared/errors.hpp"

#include <expected>

namespace server::app
{

SendFriendshipRequestUseCase::SendFriendshipRequestUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::IUserRepository& user_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , user_repo_(user_repo)
    , logger_(logger)
{}

auto SendFriendshipRequestUseCase::execute(
    const ports::driving::SendRequestCommand& cmd
)
    -> std::expected<shd::FriendshipId, domain::FriendError>
{
    if (auto inv_res { domain::Friendship::create(cmd.caller_id, cmd.target_id) }; !inv_res)
    {
        return std::unexpected(domain::FriendError::FriendshipInvariantViolation);
    }

    const auto find_recipient_res { user_repo_.find_by_id(cmd.target_id) };
    if (!find_recipient_res)
    {
        logger_.error("Failed to find recipient user id={}", cmd.target_id.value());
        return std::unexpected(domain::FriendError::InternalError);
    }
    if (!find_recipient_res->has_value())
    {
        return std::unexpected(domain::FriendError::NotFound);
    }

    const auto res {
        friendship_repo_.create_or_reopen_pending(cmd.caller_id, cmd.target_id)
    };
    if (!res)
    {
        switch (res.error())
        {
        case domain::RepoError::AlreadyExists:
            return std::unexpected(domain::FriendError::AlreadyExists);

        default:
            logger_.error(
                "Failed to create or reopen friendship request (caller={}, target={})",
                cmd.caller_id.value(),
                cmd.target_id.value()
            );
            return std::unexpected(domain::FriendError::InternalError);
        }
    }

    return *res;
}

} // namespace server::app
