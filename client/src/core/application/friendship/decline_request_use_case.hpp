#ifndef CLIENT_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IDeclineFriendshipRequest;
}

namespace client::app
{

class DeclineFriendshipRequestUseCase final : public ports::driving::IDeclineFriendshipRequest
{
public:
    explicit DeclineFriendshipRequestUseCase(ports::driven::IDeclineFriendshipRequest& service);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IDeclineFriendshipRequest& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_DECLINE_REQUEST_USE_CASE_HPP
