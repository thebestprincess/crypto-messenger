#pragma once

#include "core/ports/driving/send_fragment.hpp"
#include "core/ports/driving/cancel_transfer.hpp"
#include "core/ports/driven/message_broker.hpp"
#include "core/ports/driven/token_service.hpp"

#include "message.grpc.pb.h"

namespace server::adapters::driving
{

class MessagingGrpcHandler final
    : public ::messenger::messaging::MessageService::Service
{
public:
    MessagingGrpcHandler(
        ports::driven::ISessionTokenService& token_service,
        ports::driving::ISendFragment& send_fragment_uc,
        ports::driven::IMessageBroker& broker,
        ports::driving::ICancelTransfer& cancel
    );

    auto SendFragment(
        grpc::ServerContext* ctx,
        const ::messenger::messaging::SendFragmentRequest* req,
        ::messenger::messaging::SendFragmentResponse* /*resp*/
    ) -> grpc::Status override;

    auto AckFragment(
        grpc::ServerContext* ctx,
        const ::messenger::messaging::AckFragmentRequest* req,
        ::messenger::messaging::AckFragmentResponse* resp
    ) -> grpc::Status override;

    auto GetFileDelivery(
        grpc::ServerContext* ctx,
        const ::messenger::messaging::GetFileDeliveryRequest* req,
        ::messenger::messaging::GetFileDeliveryResponse* resp
    ) -> grpc::Status override;

    auto CancelTransfer(
        grpc::ServerContext* ctx,
        const ::messenger::messaging::CancelTransferRequest* req,
        ::messenger::messaging::TransferControlResponse* resp
    ) -> grpc::Status override;

    auto AckTransferCancellation(
        grpc::ServerContext* ctx,
        const ::messenger::messaging::AckTransferCancellationRequest* req,
        ::messenger::messaging::TransferControlResponse* resp
    ) -> grpc::Status override;

private:
     [[nodiscard]] static auto to_status(domain::MessageError error) -> grpc::Status;

private:
    ports::driven::ISessionTokenService& token_service_;
    ports::driving::ISendFragment& send_fragment_uc_;
    ports::driven::IMessageBroker& broker_;
    ports::driving::ICancelTransfer& cancel_;
};

} // namespace server::adapters::driving
