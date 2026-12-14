#ifndef CLIENT_CORE_APPLICATION_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP

#include "core/ports/driving/chat_service.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"

namespace client::ports::driven
{
class IConnectToChat;
}

namespace client::app
{

class LocalChatSync;

class ConnectToChatUseCase final : public ports::driving::IConnectToChat
{
public:
    ConnectToChatUseCase(
        ports::driven::IConnectToChat& remote,
        LocalChatSync& chats,
        ports::driving::IChatKeyExchange& keys
    );

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ports::ServerResult<ports::ConnectToChatResult> override;

private:
    ports::driven::IConnectToChat& remote_;
    LocalChatSync& chats_;
    ports::driving::IChatKeyExchange& keys_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP
