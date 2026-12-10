#include "get_my_chats_use_case.hpp"

#include <utility>

namespace server::app
{

GetMyChatsUseCase::GetMyChatsUseCase(
    ports::driven::ISecretChatRepository& secret_chat_repo,
    ports::driven::ILogger& logger
)
    : secret_chat_repo_(secret_chat_repo)
    , logger_(logger)
{}

auto GetMyChatsUseCase::execute(const ports::driving::GetMyChatsRequest& cmd)
    -> std::expected<ports::driving::GetMyChatsResponse, domain::ChatError>
{
    auto chats { secret_chat_repo_.find_summaries_for(cmd.caller) };
    if (!chats)
    {
        logger_.error("Failed to load secret chats for user id={}", cmd.caller.value());
        return std::unexpected(domain::ChatError::InternalError);
    }

    return ports::driving::GetMyChatsResponse{ std::move(*chats) };
}

} // namespace server::app
