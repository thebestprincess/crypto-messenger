#ifndef CLIENT_APP_CHAT_PROFILE_HPP
#define CLIENT_APP_CHAT_PROFILE_HPP

#include "core/ports/driven/event_stream.hpp"
#include "core/ports/driven/chat_service.hpp"
#include "core/ports/driven/messaging_service.hpp"
#include "core/ports/driving/chat_session.hpp"

#include "config.hpp"
#include <memory>
#include <string_view>

namespace client::app
{

struct ChatProfilePorts
{
    ports::driven::ICreateChat& create_chat;
    ports::driven::IConnectToChat& connect_to_chat;
    ports::driven::ICloseChat& close_chat;
    ports::driven::IGetMyChats& get_my_chats;
    ports::driven::ISubscribeEvents& subscribe_events;
    ports::driven::ISendFragment& send_fragment;
    ports::driven::IAckFragment& ack_fragment;
    ports::driven::ITransferControl& transfers;
};

[[nodiscard]] auto open_chat_session(
    const ChatProfilePorts& dependencies,
    const Config& config,
    std::string_view login
) -> ports::ServerResult<std::unique_ptr<ports::driving::IChatSession>>;

} // namespace client::app

#endif // CLIENT_APP_CHAT_PROFILE_HPP
