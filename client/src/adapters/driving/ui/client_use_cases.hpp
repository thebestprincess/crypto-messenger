#ifndef CLIENT_ADAPTERS_DRIVING_UI_CLIENT_USE_CASES_HPP
#define CLIENT_ADAPTERS_DRIVING_UI_CLIENT_USE_CASES_HPP

#include "core/ports/driving/auth_service.hpp"
#include "core/ports/driving/chat_session.hpp"
#include "core/ports/driving/friendship_service.hpp"

#include <functional>
#include <memory>
#include <string_view>

namespace client::adapters::driving
{

struct ClientUseCases
{
    ports::driving::IRegisterUser& register_user;
    ports::driving::ILoginUser& login_user;
    ports::driving::ISendFriendshipRequest& send_request;
    ports::driving::IAcceptFriendshipRequest& accept_request;
    ports::driving::IDeclineFriendshipRequest& decline_request;
    ports::driving::IRemoveFriend& remove_friend;
    ports::driving::IUnblockFriend& unblock_friend;
    ports::driving::IGetFriends& get_friends;
    ports::driving::IGetPendingRequests& get_pending_requests;
    ports::driving::IDisconnectFromChat& disconnect_from_chat;
    std::function<ports::ServerResult<std::unique_ptr<ports::driving::IChatSession>>(std::string_view)> open_chat_session;
};

} // namespace client::adapters::driving

#endif // CLIENT_ADAPTERS_DRIVING_UI_CLIENT_USE_CASES_HPP
