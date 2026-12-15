#pragma once

#include "core/ports/driven/message_broker.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driving/cancel_transfer.hpp"

namespace server::app
{

class CancelTransferUseCase final : public ports::driving::ICancelTransfer
{
public:
    CancelTransferUseCase(
        ports::driven::ISecretChatRepository& chats,
        ports::driven::IMessageBroker& broker
    );

    [[nodiscard]] auto execute(const ports::driving::CancelTransferCommand& command)
        -> std::expected<void, domain::MessageError> override;

private:
    ports::driven::ISecretChatRepository& chats_;
    ports::driven::IMessageBroker& broker_;
};

} // namespace server::app
