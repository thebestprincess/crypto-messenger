#include "get_chat_history_use_case.hpp"

#include <utility>

namespace client::app
{

GetChatHistoryUseCase::GetChatHistoryUseCase(
    ports::driven::ILocalMessageRepository& messages
)
    : messages_(messages)
{}

auto GetChatHistoryUseCase::execute(
    shd::ChatId chat,
    bool mark_read
) const
    -> ports::ServerResult<std::vector<domain::LocalMessage>>
{
    auto result { mark_read ? messages_.read_for_chat(chat) : messages_.find_for_chat(chat) };
    if (!result)
    {
        return std::unexpected(domain::ServerError { domain::ServerErrorKind::LocalStorage, "Could not read the chat history" });
    }
    return std::move(*result);
}

} // namespace client::app
