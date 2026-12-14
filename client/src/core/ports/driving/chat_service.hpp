#ifndef CLIENT_CORE_PORTS_DRIVING_CHAT_SERVICE_HPP
#define CLIENT_CORE_PORTS_DRIVING_CHAT_SERVICE_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <vector>

namespace client::ports::driving
{

class ICreateChat
{
public:
    virtual ~ICreateChat() = default;

    [[nodiscard]] virtual auto execute(
        const shd::SessionToken& token,
        const CreateChatCommand& command
    ) -> ServerResult<shd::ChatId> = 0;
};

class IConnectToChat
{
public:
    virtual ~IConnectToChat() = default;

    [[nodiscard]] virtual auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ServerResult<ConnectToChatResult> = 0;
};

class IDisconnectFromChat
{
public:
    virtual ~IDisconnectFromChat() = default;

    [[nodiscard]] virtual auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ServerResult<void> = 0;
};

class ICloseChat
{
public:
    virtual ~ICloseChat() = default;

    [[nodiscard]] virtual auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ServerResult<void> = 0;
};

class IGetMyChats
{
public:
    virtual ~IGetMyChats() = default;

    [[nodiscard]] virtual auto execute(const shd::SessionToken& token)
        -> ServerResult<std::vector<ChatSummary>> = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_CORE_PORTS_DRIVING_CHAT_SERVICE_HPP
