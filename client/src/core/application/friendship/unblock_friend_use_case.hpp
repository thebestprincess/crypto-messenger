#ifndef CLIENT_APP_FRIENDSHIP_UNBLOCK_FRIEND_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_UNBLOCK_FRIEND_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IUnblockFriend;
}

namespace client::app
{

class UnblockFriendUseCase final : public ports::driving::IUnblockFriend
{
public:
    explicit UnblockFriendUseCase(ports::driven::IUnblockFriend& service);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IUnblockFriend& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_UNBLOCK_FRIEND_USE_CASE_HPP
