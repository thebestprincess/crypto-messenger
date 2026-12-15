#pragma once

#include "core/ports/driven/message_broker.hpp"

#include <chrono>
#include <memory>
#include <string>

namespace server::ports::driven
{
class ILogger;
}

namespace server::adapters::driven
{

class RabbitMqMessageBroker final : public ports::driven::IMessageBroker
{
public:
    struct Config
    {
        std::string host { "127.0.0.1" };
        int port { 5672 };
        std::string vhost { "/" };
        std::string user { "messenger" };
        std::string password;
        std::chrono::milliseconds rpc_timeout { 2000 };
        std::chrono::milliseconds handshake_timeout { 8000 };
        std::chrono::milliseconds reconnect_delay { 1000 };
    };

    RabbitMqMessageBroker(Config config, ports::driven::ILogger& logger);
    ~RabbitMqMessageBroker() override;

    [[nodiscard]]
    auto enqueue(
        shd::UserId recipient,
        shd::EncryptedFragment fragment
    ) -> std::expected<void, ports::driven::BrokerError> override;

    [[nodiscard]] auto claim_next(shd::UserId recipient)
        -> std::optional<shd::EncryptedFragment> override;

    [[nodiscard]]
    auto acknowledge(
        shd::UserId recipient,
        const ports::driven::FragmentId& id
    ) -> bool override;

    [[nodiscard]]
    auto cancel_file(
        const shd::TransferId& id,
        shd::UserId recipient,
        bool by_sender
    ) -> std::expected<void, ports::driven::CancelTransferError> override;

    auto cancel_files_for_disconnect(
        shd::ChatId chat,
        shd::UserId user
    ) -> void override;

    [[nodiscard]] auto file_delivery(const shd::TransferId& id)
        -> std::optional<ports::driven::FileDeliveryState> override;

    [[nodiscard]] auto claim_cancellation(shd::UserId user)
        -> std::optional<shd::TransferCancelled> override;

    [[nodiscard]]
    auto acknowledge_cancellation(
        shd::UserId user,
        const shd::TransferId& id
    ) -> bool override;

    void release(shd::UserId recipient) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace server::adapters::driven
