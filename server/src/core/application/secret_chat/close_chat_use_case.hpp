#ifndef SERVER_APP_SECRET_CHAT_CLOSE_CHAT_USE_CASE_HPP
#define SERVER_APP_SECRET_CHAT_CLOSE_CHAT_USE_CASE_HPP

#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driving/secret_chat_service.hpp"
#include "core/ports/driven/event_publisher.hpp"

namespace server::app
{

class CloseChatUseCase final : public ports::driving::ICloseChat
{
public:
    CloseChatUseCase(
        ports::driven::ISecretChatRepository& secret_chat_repo,
        ports::driven::IChatConnectionRegistry& connection_registry,
        ports::driven::IEventPublisher& event_publisher_,
        ports::driven::ILogger& logger
    );

    [[nodiscard]]
    auto execute(const ports::driving::CloseChatRequest& cmd)
        -> std::expected<ports::driving::CloseChatResponse, domain::ChatError> override;

private:
    auto close_once(const ports::driving::CloseChatRequest& cmd)
        -> std::expected<ports::driving::CloseChatResponse, domain::ChatError>;

    ports::driven::ISecretChatRepository& secret_chat_repo_;
    ports::driven::IChatConnectionRegistry& connection_registry_;
    ports::driven::IEventPublisher& event_publisher_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_SECRET_CHAT_CLOSE_CHAT_USE_CASE_HPP
