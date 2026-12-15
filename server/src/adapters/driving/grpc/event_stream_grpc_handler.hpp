#ifndef SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP
#define SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP

#include "core/ports/driven/event_publisher.hpp"
#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driven/message_broker.hpp"
#include "core/ports/driven/token_service.hpp"

#include "event_stream.grpc.pb.h"
#include "event_stream.pb.h"
#include <chrono>
#include <grpcpp/server_context.h>
#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

class EventStreamGrpcHandler : public messenger::events::EventStreamService::Service
{
public:
    EventStreamGrpcHandler(
        ports::driven::ISessionTokenService& token_service_,
        ports::driven::IEventBus& event_bus,
        ports::driven::IMessageBroker& broker,
        const ports::driven::IChatConnectionRegistry& connections,
        std::chrono::milliseconds poll_interval
    );

    auto Subscribe(
        grpc::ServerContext* ctx,
        const messenger::events::SubscribeRequest* req,
        grpc::ServerWriter<messenger::events::SubscribeResponse>* writer
    ) -> grpc::Status override;

private:
    ports::driven::ISessionTokenService& token_service_;
    ports::driven::IEventBus& event_bus_;
    ports::driven::IMessageBroker& broker_;
    const ports::driven::IChatConnectionRegistry& connections_;
    std::chrono::milliseconds poll_interval_;

    struct SubscriptionGuard
    {
        ports::driven::IEventBus& bus;
        ports::driven::IMessageBroker& broker;
        shd::UserId user;
        const ports::driven::IEventBus::Subscription& queue;

        ~SubscriptionGuard();
    };
};

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP
