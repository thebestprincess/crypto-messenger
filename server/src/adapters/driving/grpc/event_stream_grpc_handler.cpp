#include "event_stream_grpc_handler.hpp"

#include "adapters/encrypted_fragment_proto.hpp"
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
    messenger::events::SubscribeResponse response;
    *response.mutable_fragment() = encode_fragment(fragment);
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

auto cancellation_response(const shd::TransferCancelled& cancelled)
    -> messenger::events::SubscribeResponse
{
    messenger::events::SubscribeResponse response;

    auto* notice { response.mutable_transfer_cancelled() };
    notice->set_by_sender(cancelled.by_sender);
    notice->set_disconnected(cancelled.disconnected);

    auto* transfer { notice->mutable_transfer() };
    transfer->set_chat_id(cancelled.transfer.chat.value());
    transfer->set_sender_id(cancelled.transfer.sender.value());
    transfer->set_message_id(cancelled.transfer.message.value());

    return response;
}

} // namespace

EventStreamGrpcHandler::EventStreamGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driven::IEventBus& event_bus,
    ports::driven::IMessageBroker& broker,
    const ports::driven::IChatConnectionRegistry& connections,
    std::chrono::milliseconds poll_interval
)
    : token_service_(token_service)
    , event_bus_(event_bus)
    , broker_(broker)
    , connections_(connections)
    , poll_interval_(poll_interval)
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
        auto event { queue->pop_for(poll_interval_) };
        if (!event && event.error() == ports::driven::SubscriptionError::Closed)
        {
            return { grpc::StatusCode::UNAVAILABLE, "Subscription queue closed" };
        }
        if (ctx->IsCancelled() || (event && !writer->Write(event_response(*event))))
        {
            break;
        }

        if (const auto cancelled { broker_.claim_cancellation(*caller_res) };
            cancelled && !writer->Write(cancellation_response(*cancelled)))
        {
            break;
        }

        const auto fragment { broker_.claim_next(*caller_res) };
        if (!fragment)
        {
            continue;
        }

        const auto recipient_attached { connections_.is_attached(fragment->chat_id(), *caller_res) };
        const auto sender_attached { connections_.is_attached(fragment->chat_id(), fragment->sender_id()) };
        if (!recipient_attached || !sender_attached)
        {
            return {grpc::StatusCode::UNAVAILABLE, "Could not check secret chat connection"};
        }
        if (!*recipient_attached || !*sender_attached)
        {
            broker_.cancel_files_for_disconnect(fragment->chat_id(), !*recipient_attached ? *caller_res : fragment->sender_id());
            if (!broker_.acknowledge(
                    *caller_res,
                    {
                        fragment->chat_id(),
                        fragment->sender_id(),
                        fragment->message_id(),
                        fragment->chunk_index()
                    }
            ))
            {
                return {grpc::StatusCode::UNAVAILABLE, "Could not discard fragment for disconnected chat"};
            }
            continue;
        }

        if (!writer->Write(fragment_response(*fragment)))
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
