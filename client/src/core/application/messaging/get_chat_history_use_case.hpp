#pragma once

#include "core/ports/driven/local_message_repository.hpp"
#include "core/ports/driving/chat_history_service.hpp"

namespace client::app
{

class GetChatHistoryUseCase final : public ports::driving::IGetChatHistory
{
public:
    explicit GetChatHistoryUseCase(ports::driven::ILocalMessageRepository& messages);

    [[nodiscard]]
    auto execute(
        shd::ChatId chat,
        bool mark_read = false
    ) const -> ports::ServerResult<std::vector<domain::LocalMessage>> override;

private:
    ports::driven::ILocalMessageRepository& messages_;
};

} // namespace client::app
