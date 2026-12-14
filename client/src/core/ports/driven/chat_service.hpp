#ifndef CLIENT_PORTS_DRIVEN_CHAT_SERVICE_HPP
#define CLIENT_PORTS_DRIVEN_CHAT_SERVICE_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <vector>

namespace client::ports::driven
{

class ICreateChat
{
public:
    virtual ~ICreateChat() = default;

    [[nodiscard]]
    virtual auto create_chat(
        const shd::SessionToken& token,
        const CreateChatCommand& command
    ) -> ServerResult<shd::ChatId> = 0;
};

class IConnectToChat
{
public:
    virtual ~IConnectToChat() = default;

    [[nodiscard]]
    virtual auto connect_to_chat(
        const shd::SessionToken& token,
        const ConnectToChatCommand& command
    ) -> ServerResult<ChatConnection> = 0;
};

class IDisconnectFromChat
{
public:
    virtual ~IDisconnectFromChat() = default;

    [[nodiscard]]
    virtual auto disconnect_from_chat(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ServerResult<void> = 0;
};

class ICloseChat
{
public:
    virtual ~ICloseChat() = default;

    [[nodiscard]]
    virtual auto close_chat(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ServerResult<void> = 0;
};

class IGetMyChats
{
public:
    virtual ~IGetMyChats() = default;

    [[nodiscard]] virtual auto get_my_chats(const shd::SessionToken& token)
        -> ServerResult<std::vector<ChatSummary>> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_PORTS_DRIVEN_CHAT_SERVICE_HPP
