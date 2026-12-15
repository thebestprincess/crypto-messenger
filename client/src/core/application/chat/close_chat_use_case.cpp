#include "close_chat_use_case.hpp"

#include "local_chat_sync.hpp"
#include "core/ports/driven/chat_service.hpp"

namespace client::app
{

CloseChatUseCase::CloseChatUseCase(
    ports::driven::ICloseChat& remote,
    LocalChatSync& chats,
    ports::driving::IChatKeyExchange& keys
)
    : remote_(remote)
    , chats_(chats)
    , keys_(keys)
{}

auto CloseChatUseCase::execute(
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> ports::ServerResult<void>
{
    if (const auto result { remote_.close_chat(token, chat) }; !result)
    {
        return result;
    }

    const auto erased { keys_.close(chat) };
    if (const auto saved { chats_.update_state(token, chat, domain::LocalChat::State::Closed) }; !saved)
    {
        auto error { saved.error() };
        error.message = "Server closed the chat. Local sync failed: " + error.message;
        return std::unexpected(std::move(error));
    }
    return erased;
}

} // namespace client::app
