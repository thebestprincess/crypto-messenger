#ifndef SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP
#define SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP

#include "adapters/driven/events/in_memory_event_bus.hpp"
#include "core/ports/driven/token_service.hpp"

#include "event_stream.grpc.pb.h"
#include "event_stream.pb.h"
#include <grpcpp/server_context.h>
#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

class EventStreamGrpcHandler : public messenger::events::EventStreamService::Service
{
public:
    EventStreamGrpcHandler(
        ports::driven::ISessionTokenService& token_service_,
        driven::InMemoryEventBus& event_bus_
    );

    auto Subscribe(
        grpc::ServerContext* ctx,
        const messenger::events::SubscribeRequest* req,
        grpc::ServerWriter<messenger::events::SubscribeResponse>* writer
    ) -> grpc::Status override;

private:
    ports::driven::ISessionTokenService& token_service_;
    driven::InMemoryEventBus& event_bus_;

    struct SubscriptionGuard
    {
        driven::InMemoryEventBus& bus;
        shd::UserId user;
        const std::shared_ptr<driven::InMemoryEventBus::Queue>& queue;

        ~SubscriptionGuard();
    };
};

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_EVENT_STREAM_GRPC_HANDLER_HPP
