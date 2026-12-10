#pragma once

#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driving/secret_chat_service.hpp"

namespace server::app
{

class DisconnectFromChatUseCase final : public ports::driving::IDisconnectFromChat
{
public:
    DisconnectFromChatUseCase(
        ports::driven::IChatConnectionRegistry& connection_registry,
        ports::driven::ILogger& logger
    );

    [[nodiscard]]
    auto execute(const ports::driving::DisconnectFromChatRequest& cmd)
        -> std::expected<ports::driving::DisconnectFromChatResponse, domain::ChatError> override;

private:
    ports::driven::IChatConnectionRegistry& connection_registry_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app
