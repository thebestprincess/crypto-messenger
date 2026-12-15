#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_EVENT_STREAM_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_EVENT_STREAM_GRPC_CLIENT_HPP

#include "core/ports/driven/event_stream.hpp"

#include <grpcpp/channel.h>

#include <chrono>
#include <memory>

namespace client::adapters::driven
{

class EventStreamGrpcClient final : public ports::driven::ISubscribeEvents
{
public:
    explicit EventStreamGrpcClient(std::shared_ptr<grpc::Channel> channel,
        std::chrono::milliseconds ready_timeout, std::chrono::milliseconds reconnect_delay);

    [[nodiscard]] auto subscribe_events(
        const shd::SessionToken& token,
        ports::driven::EventStreamCallbacks callbacks
    ) -> ports::ServerResult<std::unique_ptr<ports::IEventSubscription>> override;

private:
    std::shared_ptr<grpc::Channel> channel_;
    std::chrono::milliseconds ready_timeout_;
    std::chrono::milliseconds reconnect_delay_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_EVENT_STREAM_GRPC_CLIENT_HPP
