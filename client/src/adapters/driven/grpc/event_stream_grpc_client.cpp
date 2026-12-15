#include "event_stream_grpc_client.hpp"

#include "grpc_event_subscription.hpp"

#include <utility>

namespace client::adapters::driven
{

using ports::ServerResult;

EventStreamGrpcClient::EventStreamGrpcClient(
    std::shared_ptr<grpc::Channel> channel,
    std::chrono::milliseconds ready_timeout, std::chrono::milliseconds reconnect_delay
)
    : channel_(std::move(channel))
    , ready_timeout_(ready_timeout)
    , reconnect_delay_(reconnect_delay)
{}

auto EventStreamGrpcClient::subscribe_events(
    const shd::SessionToken& token,
    ports::driven::EventStreamCallbacks callbacks
)
    -> ServerResult<std::unique_ptr<ports::IEventSubscription>>
{
    auto subscription { std::make_unique<GrpcEventSubscription>(channel_, token, std::move(callbacks), ready_timeout_, reconnect_delay_) };
    if (auto result { subscription->start() }; !result)
    {
        return std::unexpected(std::move(result.error()));
    }

    return std::unique_ptr<ports::IEventSubscription>(std::move(subscription));
}

} // namespace client::adapters::driven
