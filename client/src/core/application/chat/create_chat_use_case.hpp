#ifndef CLIENT_CORE_APPLICATION_CHAT_CREATE_CHAT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_CHAT_CREATE_CHAT_USE_CASE_HPP

#include "core/ports/driving/chat_service.hpp"

namespace client::ports::driven
{
class ICreateChat;
}

namespace client::app
{

class LocalChatSync;

class CreateChatUseCase final : public ports::driving::ICreateChat
{
public:
    CreateChatUseCase(ports::driven::ICreateChat& remote, LocalChatSync& chats);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        const ports::CreateChatCommand& command
    ) -> ports::ServerResult<shd::ChatId> override;

private:
    ports::driven::ICreateChat& remote_;
    LocalChatSync& chats_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_CHAT_CREATE_CHAT_USE_CASE_HPP
