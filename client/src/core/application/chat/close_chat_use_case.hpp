#ifndef CLIENT_CORE_APPLICATION_CHAT_CLOSE_CHAT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_CHAT_CLOSE_CHAT_USE_CASE_HPP

#include "core/ports/driving/chat_service.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"

namespace client::ports::driven
{
class ICloseChat;
}

namespace client::app
{

class LocalChatSync;

class CloseChatUseCase final : public ports::driving::ICloseChat
{
public:
    CloseChatUseCase(
        ports::driven::ICloseChat& remote,
        LocalChatSync& chats,
        ports::driving::IChatKeyExchange& keys
    );

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::ICloseChat& remote_;
    LocalChatSync& chats_;
    ports::driving::IChatKeyExchange& keys_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_CHAT_CLOSE_CHAT_USE_CASE_HPP
