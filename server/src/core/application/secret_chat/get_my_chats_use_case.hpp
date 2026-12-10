#ifndef SERVER_APP_SECRET_CHAT_GET_MY_CHATS_USE_CASE_HPP
#define SERVER_APP_SECRET_CHAT_GET_MY_CHATS_USE_CASE_HPP

#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driving/secret_chat_service.hpp"

namespace server::app
{

class GetMyChatsUseCase final : public ports::driving::IGetMyChats
{
public:
    GetMyChatsUseCase(
        ports::driven::ISecretChatRepository& secret_chat_repo,
        ports::driven::ILogger& logger
    );

    [[nodiscard]]
    auto execute(const ports::driving::GetMyChatsRequest& cmd)
        -> std::expected<ports::driving::GetMyChatsResponse, domain::ChatError> override;

private:
    ports::driven::ISecretChatRepository& secret_chat_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_SECRET_CHAT_GET_MY_CHATS_USE_CASE_HPP
