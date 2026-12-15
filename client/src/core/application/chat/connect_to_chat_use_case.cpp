#include "connect_to_chat_use_case.hpp"

#include "local_chat_sync.hpp"
#include "core/ports/driven/chat_service.hpp"

#include <utility>

namespace client::app
{

ConnectToChatUseCase::ConnectToChatUseCase(
    ports::driven::IConnectToChat& remote,
    LocalChatSync& chats,
    ports::driving::IChatKeyExchange& keys
)
    : remote_(remote)
    , chats_(chats)
    , keys_(keys)
{}

auto ConnectToChatUseCase::execute(
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> ports::ServerResult<ports::ConnectToChatResult>
{
    using State = domain::LocalChat::State;
    auto key { keys_.prepare(chat) };
    if (!key)
    {
        return std::unexpected(std::move(key.error()));
    }

    auto result { remote_.connect_to_chat(token, {chat, std::move(*key)}) };
    if (!result)
    {
        return std::unexpected(std::move(result.error()));
    }
    if ((result->state != State::Waiting_for_peer && result->state != State::Active)
        || (result->state == State::Active) != result->peer_dh_public_key.has_value())
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::InvalidResponse,
            "Invalid chat state or peer key in connect response"
        });
    }
    const auto saved { chats_.update_state(token, chat, result->state) };
    if (!saved)
    {
        auto error { saved.error() };
        error.message = "Server connected the chat. Local sync failed: " + error.message;
        return std::unexpected(std::move(error));
    }
    if (*saved == State::Closed)
    {
        if (const auto erased { keys_.close(chat) }; !erased)
        {
            return std::unexpected(erased.error());
        }
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::ChatClosed,
            "Chat closed while connecting"
        });
    }
    if (result->peer_dh_public_key)
    {
        auto completed { keys_.complete(chat, *result->peer_dh_public_key) };
        if (!completed)
        {
            return std::unexpected(std::move(completed.error()));
        }
    }

    const bool ready { keys_.has_key(chat) };
    return ports::ConnectToChatResult{ready ? State::Active : *saved, ready};
}

} // namespace client::app
