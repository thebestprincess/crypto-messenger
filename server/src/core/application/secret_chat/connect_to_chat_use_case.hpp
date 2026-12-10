#ifndef SERVER_APP_SECRET_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP
#define SERVER_APP_SECRET_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP

#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driven/event_publisher.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driving/secret_chat_service.hpp"

namespace server::app
{

class ConnectToChatUseCase final : public ports::driving::IConnectToChat
{
public:
    ConnectToChatUseCase(
        ports::driven::ISecretChatRepository& secret_chat_repo,
        ports::driven::IChatConnectionRegistry& connection_registry,
        ports::driven::IEventPublisher& event_publisher,
        ports::driven::ILogger& logger
    );

    [[nodiscard]]
    auto execute(const ports::driving::ConnectToChatRequest& cmd)
        -> std::expected<ports::driving::ConnectToChatResponse, domain::ChatError> override;

private:
    auto connect_once(const ports::driving::ConnectToChatRequest& cmd)
        -> std::expected<ports::driving::ConnectToChatResponse, domain::ChatError>;

private:
    ports::driven::ISecretChatRepository& secret_chat_repo_;
    ports::driven::IChatConnectionRegistry& connection_registry_;
    ports::driven::IEventPublisher& event_publisher_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_SECRET_CHAT_CONNECT_TO_CHAT_USE_CASE_HPP
