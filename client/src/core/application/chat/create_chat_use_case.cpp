#include "create_chat_use_case.hpp"

#include "local_chat_sync.hpp"
#include "core/ports/driven/chat_service.hpp"

#include <format>
#include <utility>

namespace client::app
{

CreateChatUseCase::CreateChatUseCase(
    ports::driven::ICreateChat& remote,
    LocalChatSync& chats
)
    : remote_(remote)
    , chats_(chats)
{}

auto CreateChatUseCase::execute(
    const shd::SessionToken& token,
    const ports::CreateChatCommand& command
)
    -> ports::ServerResult<shd::ChatId>
{
    using domain::LocalChat;
    using domain::ServerError;
    using domain::ServerErrorKind;

    if (!LocalChat::validate_details(command.config, command.name))
    {
        return std::unexpected(ServerError{
            ServerErrorKind::InvalidRequest,
            "Invalid chat name or config"
        });
    }

    const auto result { remote_.create_chat(token, command) };
    if (!result)
    {
        return result;
    }

    const auto local { LocalChat::create(*result, command.peer, command.config, LocalChat::State::Created, command.name) };

    const auto saved { chats_.save(*local) };
    if (!saved)
    {
        auto error { saved.error() };
        error.message = std::format("Server created chat {}. Local sync failed: {}", *result, error.message);
        return std::unexpected(std::move(error));
    }
    return result;
}

} // namespace client::app
