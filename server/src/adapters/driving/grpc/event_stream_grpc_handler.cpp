#include "event_stream_grpc_handler.hpp"

#include "grpc_auth.hpp"

namespace server::adapters::driving
{
EventStreamGrpcHandler::EventStreamGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    driven::InMemoryEventBus& event_bus
)
    : token_service_(token_service)
    , event_bus_(event_bus)
{}

EventStreamGrpcHandler::SubscriptionGuard::~SubscriptionGuard()
{
    bus.unsubscribe(user, queue);
}

auto EventStreamGrpcHandler::Subscribe(
    grpc::ServerContext* ctx,
    const messenger::events::SubscribeRequest* /*request*/,
    grpc::ServerWriter<messenger::events::SubscribeResponse>* writer
)
    -> grpc::Status
{
    using namespace std::chrono_literals;

    const auto caller_res { authenticate(ctx, token_service_) };
    if (!caller_res)
    {
        return caller_res.error();
    }

    auto queue { event_bus_.subscribe(*caller_res) };
    if (!queue)
    {
        return { grpc::StatusCode::ALREADY_EXISTS, "Subscription already open" };
    }

    const SubscriptionGuard subscription { event_bus_, *caller_res, queue };

    ctx->AddInitialMetadata("subscription-ready", "1");
    writer->SendInitialMetadata();

    while (!ctx->IsCancelled())
    {
        auto event { queue->pop_for(250ms) };
        if (!event)
        {
            if (event.error() == driven::BusError::Timeout)
            {
                continue;
            }

            return { grpc::StatusCode::UNAVAILABLE, "Subscription queue closed" };
        }

        messenger::events::SubscribeResponse response;

        const auto* joined {
            std::get_if<ports::driven::PeerJoined>(&event->payload)
        };
        if (joined)
        {
            auto* payload { response.mutable_peer_joined() };
            payload->set_chat_id(joined->chat.value());
            payload->set_peer_dh_public_key(
                joined->peer_dh_public_key.data(),
                joined->peer_dh_public_key.size()
            );
        }
        else
        {
            const auto& closed { std::get<ports::driven::ChatClosed>(event->payload) };
            response.mutable_chat_closed()->set_chat_id(closed.chat.value());
        }

        if (!writer->Write(response))
        {
            break;
        }
    }

    return grpc::Status::OK;
}

} // namespace server::adapters::driving
