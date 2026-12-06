#ifndef SERVER_APP_FRIENDSHIP_UNBLOCK_FRIEND_USE_CASE_HPP
#define SERVER_APP_FRIENDSHIP_UNBLOCK_FRIEND_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"
#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driven/logger.hpp"

namespace server::app
{

class UnblockFriendUseCase : public ports::driving::IUnblockFriend
{
public:
    UnblockFriendUseCase(
        ports::driven::IFriendshipRepository& friendship_repo,
        ports::driven::IUserRepository& user_repo,
        ports::driven::ILogger& logger
    );

    auto execute(const ports::driving::TargetUserCommand& cmd)
        -> std::expected<void, domain::FriendError> override;

private:
    ports::driven::IFriendshipRepository& friendship_repo_;
    ports::driven::IUserRepository& user_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_FRIENDSHIP_REMOVE_FRIEND_USE_CASE_HPP
