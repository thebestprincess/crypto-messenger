#include "get_pending_requests_use_case.hpp"

#include "core/domain/shared/errors.hpp"
#include "core/ports/driving/friendship_service.hpp"
#include "shared/ids.hpp"
#include <expected>

namespace server::app
{

GetPendingRequestsUseCase::GetPendingRequestsUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , logger_(logger)
{}

auto GetPendingRequestsUseCase::execute(
    shd::UserId caller
)
        -> std::expected<ports::driving::PendingRequestsListCommand, domain::FriendError>
{
    auto find_pending_reqs_res { friendship_repo_.find_all_pending_for(caller) };
    if (!find_pending_reqs_res)
    {
        return std::unexpected(domain::FriendError::InternalError);
    }

    return ports::driving::PendingRequestsListCommand{ std::move(*find_pending_reqs_res) };
}

} // namespace server::app
