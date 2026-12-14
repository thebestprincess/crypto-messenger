#ifndef CLIENT_APP_FRIENDSHIP_GET_FRIENDS_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_GET_FRIENDS_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IGetFriends;
}

namespace client::app
{

class GetFriendsUseCase final : public ports::driving::IGetFriends
{
public:
    explicit GetFriendsUseCase(ports::driven::IGetFriends& service);

    [[nodiscard]] auto execute(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::FriendInfo>> override;

private:
    ports::driven::IGetFriends& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_GET_FRIENDS_USE_CASE_HPP
