#pragma once

#include "core/ports/driven/event_stream.hpp"
#include "shared/session_token.hpp"
#include "event_stream.grpc.pb.h"

#include <grpcpp/channel.h>
#include <grpcpp/client_context.h>

#include <chrono>
#include <future>
#include <memory>
#include <mutex>
#include <thread>

namespace client::adapters::driven
{

class GrpcEventSubscription final : public ports::IEventSubscription
{
public:
    GrpcEventSubscription(
        const std::shared_ptr<grpc::Channel>& channel,
        const shd::SessionToken& token,
        ports::driven::EventStreamCallbacks callbacks,
        std::chrono::milliseconds ready_timeout, std::chrono::milliseconds reconnect_delay
    );

    ~GrpcEventSubscription() override;

    [[nodiscard]] auto start() -> ports::ServerResult<void>;

private:
    void report_error(const domain::ServerError& error) const;

    void read_events(std::stop_token stop, std::promise<ports::ServerResult<void>>& ready);

    shd::SessionToken token_;
    std::mutex context_mutex_;
    std::shared_ptr<grpc::ClientContext> context_;
    std::unique_ptr<messenger::events::EventStreamService::Stub> stub_;
    ports::driven::EventStreamCallbacks callbacks_;
    std::chrono::milliseconds ready_timeout_;
    std::chrono::milliseconds reconnect_delay_;
    std::jthread worker_;
};

} // namespace client::adapters::driven
