#ifndef SERVER_APP_SECRET_CHAT_CREATE_CHAT_USE_CASE_HPP
#define SERVER_APP_SECRET_CHAT_CREATE_CHAT_USE_CASE_HPP

#include "core/ports/driving/secret_chat_service.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driven/friendship_repository.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/driven/logger.hpp"

namespace server::app
{

class CreateChatUseCase : public ports::driving::ICreateChat
{
public:
    CreateChatUseCase(
        ports::driven::IFriendshipRepository& friendship_repo,
        ports::driven::ISecretChatRepository& secret_chat_repo,
        ports::driven::ILogger& logger
    );

    auto execute(const ports::driving::CreateChatRequest& cmd)
        -> std::expected<ports::driving::CreateChatResponse, domain::ChatError> override;

private:
    ports::driven::IFriendshipRepository& friendship_repo_;
    ports::driven::ISecretChatRepository& secret_chat_repo_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app


#endif // SERVER_APP_SECRET_CHAT_CREATE_CHAT_USE_CASE_HPP
