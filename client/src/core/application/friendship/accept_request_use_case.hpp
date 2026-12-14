#ifndef CLIENT_APP_FRIENDSHIP_ACCEPT_REQUEST_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_ACCEPT_REQUEST_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IAcceptFriendshipRequest;
}

namespace client::app
{

class AcceptFriendshipRequestUseCase final : public ports::driving::IAcceptFriendshipRequest
{
public:
    explicit AcceptFriendshipRequestUseCase(ports::driven::IAcceptFriendshipRequest& service);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        shd::FriendshipId friendship
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IAcceptFriendshipRequest& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_ACCEPT_REQUEST_USE_CASE_HPP
