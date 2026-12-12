#include "messaging_grpc_handler.hpp"
#include "grpc_auth.hpp"

#include <print>
#include <new>

namespace server::adapters::driving
{

MessagingGrpcHandler::MessagingGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driving::ISendFragment& send_fragment_uc,
    ports::driven::IMessageBroker& broker
)
    : token_service_(token_service)
    , send_fragment_uc_(send_fragment_uc)
    , broker_(broker)
{}


auto MessagingGrpcHandler::SendFragment(
    grpc::ServerContext* ctx,
    const ::messenger::messaging::SendFragmentRequest* req,
    ::messenger::messaging::SendFragmentResponse* /*resp*/
)
    -> grpc::Status
try
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }
    if (!req->has_fragment())
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Missing fragment" };
    }

    const auto& fragment { req->fragment() };
    const auto chat_id { shd::ChatId::create(fragment.chat_id()) };
    const auto message_id { shd::MessageId::create(fragment.message_id()) };
    if (!chat_id || !message_id)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Invalid chat_id or message_id" };
    }

    if (fragment.payload_type() != ::messenger::messaging::PAYLOAD_TYPE_TEXT)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Expected TEXT payload" };
    }

    std::optional<std::span<const std::byte>> iv;
    if (fragment.has_iv())
    {
        iv = std::as_bytes(std::span{ fragment.iv() });
    }

    const auto result { send_fragment_uc_.execute({
        .caller = *caller,
        .chat_id = *chat_id,
        .message_id = *message_id,
        .chunk_index = fragment.chunk_index(),
        .is_last_chunk = fragment.is_last_chunk(),
        .iv = iv,
        .ciphertext = std::as_bytes(std::span{ fragment.ciphertext() })
    }) };

    return result ? grpc::Status::OK : to_status(result.error());
}
catch (const std::bad_alloc&)
{
    std::println(stderr, "SendFragment: memory allocation failed");
    return { grpc::StatusCode::RESOURCE_EXHAUSTED, {} };
}

auto MessagingGrpcHandler::AckFragment(
    grpc::ServerContext* ctx,
    const ::messenger::messaging::AckFragmentRequest* req,
    ::messenger::messaging::AckFragmentResponse* /*resp*/
)
    -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }

    const auto chat_id { shd::ChatId::create(req->chat_id()) };
    const auto sender_id { shd::UserId::create(req->sender_id()) };
    const auto message_id { shd::MessageId::create(req->message_id()) };
    if (!chat_id || !sender_id || !message_id)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Invalid fragment identifier" };
    }

    if (!broker_.acknowledge(*caller, { *chat_id, *sender_id, *message_id, req->chunk_index() }))
    {
        return { grpc::StatusCode::NOT_FOUND, "No matching fragment awaiting acknowledgement" };
    }

    return grpc::Status::OK;
}

auto MessagingGrpcHandler::to_status(domain::MessageError error)
    -> grpc::Status
{
    using grpc::StatusCode;
    using enum domain::MessageError;

    switch (error)
    {
    case InvalidFragment:
        return { StatusCode::INVALID_ARGUMENT, "Invalid fragment" };
    case InvalidIv:
        return { StatusCode::INVALID_ARGUMENT, "Invalid IV for chat configuration" };
    case ChatNotFound:
        return { StatusCode::NOT_FOUND, "Secret chat not found" };
    case NotAChatMember:
        return { StatusCode::PERMISSION_DENIED, "You are not a chat member" };
    case ChatNotActive:
        return { StatusCode::FAILED_PRECONDITION, "Secret chat is not active" };
    case BrokerFull:
        return { StatusCode::RESOURCE_EXHAUSTED, "Message queue is full" };
    case BrokerUnavailable:
        return { StatusCode::UNAVAILABLE, "Message broker unavailable" };
    case InternalError:
        break;
    }

    return { StatusCode::INTERNAL, "Internal server error" };
}

} // namespace server::adapters::driving
