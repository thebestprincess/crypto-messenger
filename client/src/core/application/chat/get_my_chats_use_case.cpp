#include "get_my_chats_use_case.hpp"

#include "local_chat_sync.hpp"

namespace client::app
{

GetMyChatsUseCase::GetMyChatsUseCase(
    LocalChatSync& chats
)
    : chats_(chats)
{}

auto GetMyChatsUseCase::execute(const shd::SessionToken& token)
    -> ports::ServerResult<std::vector<ports::ChatSummary>>
{
    return chats_.refresh(token);
}

} // namespace client::app
