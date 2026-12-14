#include "disconnect_from_chat_use_case.hpp"

#include "core/ports/driven/chat_service.hpp"

namespace client::app
{

DisconnectFromChatUseCase::DisconnectFromChatUseCase(
    ports::driven::IDisconnectFromChat& remote
)
    : remote_(remote)
{}

auto DisconnectFromChatUseCase::execute(
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> ports::ServerResult<void>
{
    return remote_.disconnect_from_chat(token, chat);
}

} // namespace client::app
