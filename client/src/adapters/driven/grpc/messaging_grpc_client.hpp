#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_MESSAGING_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_MESSAGING_GRPC_CLIENT_HPP

#include "core/ports/driven/messaging_service.hpp"
#include "message.grpc.pb.h"

#include <grpcpp/channel.h>

#include <chrono>
#include <memory>

namespace client::adapters::driven
{

class MessagingGrpcClient final
    : public ports::driven::ISendFragment
    , public ports::driven::IAckFragment
    , public ports::driven::ITransferControl
{
public:
    explicit MessagingGrpcClient(const std::shared_ptr<grpc::Channel>& channel, std::chrono::milliseconds timeout);

    [[nodiscard]] auto send_fragment(
        const shd::SessionToken& token,
        const ports::SendFragmentCommand& command,
        std::stop_token stop = {}
    ) -> ports::ServerResult<shd::UserId> override;

    [[nodiscard]] auto ack_fragment(
        const shd::SessionToken& token,
        const ports::AckFragmentCommand& command
    ) -> ports::ServerResult<void> override;

    [[nodiscard]] auto cancel_transfer(const shd::SessionToken& token, const ports::CancelTransferCommand& command)
        -> ports::ServerResult<void> override;
    [[nodiscard]] auto file_delivered(const shd::SessionToken& token, shd::ChatId chat,
        shd::MessageId message, std::stop_token stop) -> ports::ServerResult<bool> override;
    [[nodiscard]] auto ack_cancellation(const shd::SessionToken& token, const shd::TransferId& id)
        -> ports::ServerResult<void> override;

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<messenger::messaging::MessageService::Stub> stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_MESSAGING_GRPC_CLIENT_HPP
