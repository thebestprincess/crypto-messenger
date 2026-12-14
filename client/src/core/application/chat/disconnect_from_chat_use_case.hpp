#ifndef CLIENT_CORE_APPLICATION_CHAT_DISCONNECT_FROM_CHAT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_CHAT_DISCONNECT_FROM_CHAT_USE_CASE_HPP

#include "core/ports/driving/chat_service.hpp"

namespace client::ports::driven
{
class IDisconnectFromChat;
}

namespace client::app
{

class DisconnectFromChatUseCase final : public ports::driving::IDisconnectFromChat
{
public:
    explicit DisconnectFromChatUseCase(ports::driven::IDisconnectFromChat& remote);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IDisconnectFromChat& remote_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_CHAT_DISCONNECT_FROM_CHAT_USE_CASE_HPP
