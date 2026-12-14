#ifndef CLIENT_APP_FRIENDSHIP_SEND_REQUEST_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_SEND_REQUEST_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class ISendFriendshipRequest;
}

namespace client::app
{

class SendFriendshipRequestUseCase final : public ports::driving::ISendFriendshipRequest
{
public:
    explicit SendFriendshipRequestUseCase(ports::driven::ISendFriendshipRequest& service);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        shd::UserId target
    ) -> ports::ServerResult<shd::FriendshipId> override;

private:
    ports::driven::ISendFriendshipRequest& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_SEND_REQUEST_USE_CASE_HPP
