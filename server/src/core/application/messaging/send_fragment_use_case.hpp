#pragma once

#include "core/ports/driven/message_broker.hpp"
#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driving/send_fragment.hpp"

#include <mutex>

namespace server::app
{

class SendFragmentUseCase final : public ports::driving::ISendFragment
{
public:
    SendFragmentUseCase(
        ports::driven::ISecretChatRepository& chat_repo,
        ports::driven::IMessageBroker& broker,
        ports::driven::IChatConnectionRegistry& connections,
        std::mutex& chat_delivery_mutex
    );

    [[nodiscard]] auto execute(const ports::driving::SendFragmentCommand& cmd)
        -> std::expected<void, domain::MessageError> override;

private:
    ports::driven::ISecretChatRepository& chat_repo_;
    ports::driven::IMessageBroker& broker_;
    ports::driven::IChatConnectionRegistry& connections_;
    std::mutex& chat_delivery_mutex_;
};

} // namespace server::app
