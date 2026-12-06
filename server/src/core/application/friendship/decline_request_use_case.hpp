#ifndef SERVER_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP
#define SERVER_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP

#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/driving/friendship_service.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/domain/shared/errors.hpp"

namespace server::app
{

class DeclineFriendshipRequestUseCase : public ports::driving::IDeclineFriendshipRequest
{
public:
    DeclineFriendshipRequestUseCase(
        ports::driven::IFriendshipRepository& friendship_repo,
        ports::driven::ILogger& logger
    );

    auto execute(const ports::driving::RespondRequestCommand& cmd)
        -> std::expected<void, domain::FriendError> override;

private:
    ports::driven::IFriendshipRepository& friendship_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP
