#ifndef CLIENT_CORE_APPLICATION_CHAT_GET_MY_CHATS_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_CHAT_GET_MY_CHATS_USE_CASE_HPP

#include "core/ports/driving/chat_service.hpp"

namespace client::app
{

class LocalChatSync;

class GetMyChatsUseCase final : public ports::driving::IGetMyChats
{
public:
    explicit GetMyChatsUseCase(LocalChatSync& chats);

    [[nodiscard]] auto execute(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::ChatSummary>> override;

private:
    LocalChatSync& chats_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_CHAT_GET_MY_CHATS_USE_CASE_HPP
