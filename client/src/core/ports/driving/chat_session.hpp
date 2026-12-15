#ifndef CLIENT_PORTS_DRIVING_CHAT_SESSION_HPP
#define CLIENT_PORTS_DRIVING_CHAT_SESSION_HPP

#include "core/ports/driving/chat_service.hpp"
#include "core/ports/driving/chat_history_service.hpp"
#include "core/ports/driving/event_stream.hpp"
#include "core/ports/driving/messaging_service.hpp"

namespace client::ports::driving
{

struct ChatUseCases
{
    ICreateChat& create_chat;
    IConnectToChat& connect_to_chat;
    ICloseChat& close_chat;
    IGetMyChats& get_my_chats;
    ISubscribeEvents& subscribe_events;
    ISendMessage& send_message;
    IGetChatHistory& history;
    ICancelIncomingTransfer& cancel_incoming;
};

class IChatSession
{
public:
    virtual ~IChatSession() = default;
    [[nodiscard]] virtual auto chat_use_cases() -> ChatUseCases = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_PORTS_DRIVING_CHAT_SESSION_HPP
