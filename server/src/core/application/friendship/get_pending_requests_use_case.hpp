#ifndef SERVER_APP_FRIENDSHIP_GET_PENDING_REQUESTS_USE_CASE_HPP
#define SERVER_APP_FRIENDSHIP_GET_PENDING_REQUESTS_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"
#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/driven/logger.hpp"
#include "shared/ids.hpp"

namespace server::app
{

class GetPendingRequestsUseCase final : public ports::driving::IGetPendingRequests
{
public:
    GetPendingRequestsUseCase(
        ports::driven::IFriendshipRepository& friendship_repo,
        ports::driven::ILogger& logger
    );

    auto execute(shd::UserId caller)
        -> std::expected<ports::driving::PendingRequestsListCommand, domain::FriendError> override;

private:
    ports::driven::IFriendshipRepository& friendship_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_FRIENDSHIP_GET_FRIENDS_USE_CASE_HPP
