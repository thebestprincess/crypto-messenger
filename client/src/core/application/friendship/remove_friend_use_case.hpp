#ifndef CLIENT_APP_FRIENDSHIP_REMOVE_FRIEND_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_REMOVE_FRIEND_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IRemoveFriend;
}

namespace client::app
{

class RemoveFriendUseCase final : public ports::driving::IRemoveFriend
{
public:
    explicit RemoveFriendUseCase(ports::driven::IRemoveFriend& service);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IRemoveFriend& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_REMOVE_FRIEND_USE_CASE_HPP
