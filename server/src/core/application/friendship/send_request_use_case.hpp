#ifndef SERVER_APP_FRIENDSHIP_SEND_FRIENDSHIP_REQUEST_USE_CASE_HPP
#define SERVER_APP_FRIENDSHIP_SEND_FRIENDSHIP_REQUEST_USE_CASE_HPP

#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/driving/friendship_service.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/driven/logger.hpp"

namespace server::app
{

class SendFriendshipRequestUseCase : public ports::driving::ISendFriendshipRequest
{
public:
    SendFriendshipRequestUseCase(
        ports::driven::IFriendshipRepository& friendship_repo,
        ports::driven::IUserRepository& user_repo,
        ports::driven::ILogger& logger
    );

    auto execute(const ports::driving::SendRequestCommand& cmd)
        -> std::expected<shd::FriendshipId, domain::FriendError> override;

private:
    ports::driven::IFriendshipRepository& friendship_repo_;
    ports::driven::IUserRepository& user_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app


#endif // SERVER_APP_FRIENDSHIP_SEND_FRIENDSHIP_REQUEST_USE_CASE_HPP
