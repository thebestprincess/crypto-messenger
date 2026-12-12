#include "event_stream_grpc_handler.hpp"

#include "core/ports/driven/event_publisher.hpp"
#include "grpc_auth.hpp"

#include <print>
#include <new>

namespace server::adapters::driving
{
namespace
{

auto fragment_response(const shd::EncryptedFragment& fragment)
    -> messenger::events::SubscribeResponse
{
    namespace pb = messenger::messaging;
    messenger::events::SubscribeResponse response;
    auto* incoming { response.mutable_fragment() };
    incoming->set_sender_id(fragment.sender_id().value());
    incoming->set_accepted_at_unix_us(fragment.timestamp().to_epoch_us());

    auto* payload { incoming->mutable_fragment() };
    payload->set_chat_id(fragment.chat_id().value());
    payload->set_message_id(fragment.message_id().value());
    payload->set_chunk_index(fragment.chunk_index());
    payload->set_is_last_chunk(fragment.is_last_chunk());
    payload->set_payload_type(fragment.payload_type() == shd::EncryptedFragment::PayloadType::Text
        ? pb::PAYLOAD_TYPE_TEXT : pb::PAYLOAD_TYPE_FILE);
    if (const auto& iv { fragment.iv() }; iv)
    {
        const auto bytes { iv->bytes() };
        payload->set_iv(bytes.data(), bytes.size());
    }
    const auto ciphertext { fragment.payload() };
    payload->set_ciphertext(ciphertext.data(), ciphertext.size());
    return response;
}

auto event_response(const ports::driven::Event& event)
    -> messenger::events::SubscribeResponse
{
    messenger::events::SubscribeResponse response;
    if (const auto* joined { std::get_if<ports::driven::PeerJoined>(&event.payload) }; joined)
    {
        auto* payload { response.mutable_peer_joined() };
        payload->set_chat_id(joined->chat.value());
        payload->set_peer_dh_public_key(
            joined->peer_dh_public_key.data(), joined->peer_dh_public_key.size()
        );
    }
    else
    {
        const auto& closed { std::get<ports::driven::ChatClosed>(event.payload) };
        response.mutable_chat_closed()->set_chat_id(closed.chat.value());
    }
    return response;
}

} // namespace

EventStreamGrpcHandler::EventStreamGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driven::IEventBus& event_bus,
    ports::driven::IMessageBroker& broker
)
    : token_service_(token_service)
    , event_bus_(event_bus)
    , broker_(broker)
{}

EventStreamGrpcHandler::SubscriptionGuard::~SubscriptionGuard()
{
    broker.release(user);
    bus.unsubscribe(user, queue);
}

auto EventStreamGrpcHandler::Subscribe(
    grpc::ServerContext* ctx,
    const messenger::events::SubscribeRequest* /*request*/,
    grpc::ServerWriter<messenger::events::SubscribeResponse>* writer
)
    -> grpc::Status
try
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

    const SubscriptionGuard subscription { event_bus_, broker_, *caller_res, queue };

    ctx->AddInitialMetadata("subscription-ready", "1");
    writer->SendInitialMetadata();

    while (!ctx->IsCancelled())
    {
        auto event { queue->pop_for(250ms) };
        if (!event && event.error() == ports::driven::SubscriptionError::Closed)
        {
            return { grpc::StatusCode::UNAVAILABLE, "Subscription queue closed" };
        }
        if (ctx->IsCancelled() || (event && !writer->Write(event_response(*event))))
        {
            break;
        }
        if (const auto fragment { broker_.claim_next(*caller_res) };
            fragment && !writer->Write(fragment_response(*fragment)))
        {
            break;
        }
    }

    return grpc::Status::OK;
}
catch (const std::bad_alloc&)
{
    std::println(stderr, "EventStream.Subscribe: memory allocation failed\n");
    return { grpc::StatusCode::RESOURCE_EXHAUSTED, {} };
}

} // namespace server::adapters::driving
