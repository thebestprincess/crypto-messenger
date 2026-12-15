#include "get_my_chats_use_case.hpp"

#include "local_chat_sync.hpp"

namespace client::app
{

GetMyChatsUseCase::GetMyChatsUseCase(
    LocalChatSync& chats,
    ports::driving::IChatKeyExchange& keys
)
    : chats_(chats)
    , keys_(keys)
{}

auto GetMyChatsUseCase::execute(const shd::SessionToken& token)
    -> ports::ServerResult<std::vector<ports::ChatSummary>>
{
    auto chats { chats_.refresh(token) };
    if (chats)
    {
        for (const auto& chat : *chats)
        {
            if (chat.state == domain::LocalChat::State::Closed)
            {
                (void)keys_.close(chat.chat);
            }
        }
    }
    return chats;
}

} // namespace client::app
