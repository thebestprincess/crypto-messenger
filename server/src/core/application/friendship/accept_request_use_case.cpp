#include "accept_request_use_case.hpp"

#include "core/domain/friendship/friendship.hpp"
#include "core/domain/shared/errors.hpp"

#include <expected>

namespace server::app
{

AcceptFriendshipRequestUseCase::AcceptFriendshipRequestUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , logger_(logger)
{}

auto AcceptFriendshipRequestUseCase::execute(
    const ports::driving::RespondRequestCommand& cmd
)
    -> std::expected<void, domain::FriendError>
{
    auto req_res { friendship_repo_.find_by_id(cmd.friendship_id) };
    if (!req_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }

    auto& opt_req { *req_res };
    if (!opt_req)
    {
        return std::unexpected(domain::FriendError::NotFound);
    }

    auto res { opt_req->accept(cmd.caller_id) };
    if (!res)
    {
        return std::unexpected(domain::FriendError::FriendshipInvariantViolation);
    }

    auto save_res { friendship_repo_.save(*opt_req) };
    if (!save_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }

    return {};
}

} // namespace server::app
