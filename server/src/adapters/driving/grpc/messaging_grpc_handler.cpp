#include "messaging_grpc_handler.hpp"
#include "grpc_auth.hpp"

#include <print>
#include <new>

namespace server::adapters::driving
{

MessagingGrpcHandler::MessagingGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driving::ISendFragment& send_fragment_uc,
    ports::driven::IMessageBroker& broker,
    ports::driving::ICancelTransfer& cancel
)
    : token_service_(token_service)
    , send_fragment_uc_(send_fragment_uc)
    , broker_(broker)
    , cancel_(cancel)
{}


auto MessagingGrpcHandler::SendFragment(
    grpc::ServerContext* ctx,
    const ::messenger::messaging::SendFragmentRequest* req,
    ::messenger::messaging::SendFragmentResponse* resp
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

    namespace pb = ::messenger::messaging;
    using PayloadType = shd::EncryptedFragment::PayloadType;
    const auto type { fragment.payload_type() };
    if (type != pb::PAYLOAD_TYPE_TEXT && type != pb::PAYLOAD_TYPE_FILE)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Invalid payload type" };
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
        .payload_type = type == pb::PAYLOAD_TYPE_TEXT ? PayloadType::Text : PayloadType::File,
        .iv = iv,
        .ciphertext = std::as_bytes(std::span{ fragment.ciphertext() }),
        .file_name = fragment.has_file_name() ? std::optional<std::string_view>{fragment.file_name()} : std::nullopt,
        .plaintext_size = fragment.has_plaintext_size() ? std::optional{fragment.plaintext_size()} : std::nullopt
    }) };

    if (!result)
    {
        return to_status(result.error());
    }
    resp->set_sender_id(caller->value());
    return grpc::Status::OK;
}
catch (const std::bad_alloc&)
{
    std::println(stderr, "SendFragment: memory allocation failed");
    return { grpc::StatusCode::RESOURCE_EXHAUSTED, {} };
}

auto MessagingGrpcHandler::AckFragment(
    grpc::ServerContext* ctx,
    const ::messenger::messaging::AckFragmentRequest* req,
    ::messenger::messaging::AckFragmentResponse* resp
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

    using ports::driven::FileDeliveryState;
    const auto state { broker_.file_delivery({*chat_id, *sender_id, *message_id}) };
    resp->set_cancelled(state == FileDeliveryState::Cancelled || state == FileDeliveryState::Disconnected);
    return grpc::Status::OK;
}

auto MessagingGrpcHandler::GetFileDelivery(
    grpc::ServerContext* ctx,
    const ::messenger::messaging::GetFileDeliveryRequest* req,
    ::messenger::messaging::GetFileDeliveryResponse* resp
) -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller) return caller.error();
    const auto chat { shd::ChatId::create(req->chat_id()) };
    const auto message { shd::MessageId::create(req->message_id()) };
    if (!chat || !message)
    {
        return {grpc::StatusCode::INVALID_ARGUMENT, "Invalid file transfer identifier"};
    }

    using ports::driven::FileDeliveryState;
    const auto state { broker_.file_delivery({*chat, *caller, *message}) };
    if (!state) return to_status(domain::MessageError::TransferNotFound);
    switch (*state)
    {
    case FileDeliveryState::Cancelled:
        return to_status(domain::MessageError::TransferCancelled);
    case FileDeliveryState::Disconnected:
        return {grpc::StatusCode::FAILED_PRECONDITION, "File transfer cancelled: a participant disconnected from the chat"};
    case FileDeliveryState::Delivered:
    case FileDeliveryState::Pending:
        resp->set_delivered(*state == FileDeliveryState::Delivered);
        return grpc::Status::OK;
    }
    return {grpc::StatusCode::INTERNAL, "Unknown file transfer state"};
}

auto MessagingGrpcHandler::CancelTransfer(
    grpc::ServerContext* ctx, const ::messenger::messaging::CancelTransferRequest* req,
    ::messenger::messaging::TransferControlResponse*
) -> grpc::Status
try
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }
    const auto chat { shd::ChatId::create(req->chat_id()) };
    const auto message { shd::MessageId::create(req->message_id()) };
    const auto sender { shd::UserId::create(req->sender_id()) };
    if (!chat || !message || (req->has_sender_id() && !sender))
    {
        return {grpc::StatusCode::INVALID_ARGUMENT, "Invalid transfer identifier"};
    }
    const auto result { cancel_.execute({ *caller, *chat, *message,
        req->has_sender_id() ? std::optional{*sender} : std::nullopt }) };
    return result ? grpc::Status::OK : to_status(result.error());
}
catch (const std::bad_alloc&)
{
    return { grpc::StatusCode::RESOURCE_EXHAUSTED, {} };
}

auto MessagingGrpcHandler::AckTransferCancellation(
    grpc::ServerContext* ctx, const ::messenger::messaging::AckTransferCancellationRequest* req,
    ::messenger::messaging::TransferControlResponse*
) -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }
    const auto chat { shd::ChatId::create(req->transfer().chat_id()) };
    const auto sender { shd::UserId::create(req->transfer().sender_id()) };
    const auto message { shd::MessageId::create(req->transfer().message_id()) };
    if (!chat || !sender || !message)
    {
        return {grpc::StatusCode::INVALID_ARGUMENT, "Invalid transfer identifier"};
    }
    if (!broker_.acknowledge_cancellation(*caller, {*chat, *sender, *message}))
    {
        return {grpc::StatusCode::NOT_FOUND, "No matching transfer cancellation"};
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
    case TransferCancelled:
        return { StatusCode::CANCELLED, "File transfer cancelled" };
    case TransferFinished:
        return { StatusCode::FAILED_PRECONDITION, "File transfer already finished" };
    case TransferNotFound:
        return { StatusCode::NOT_FOUND, "File transfer not found" };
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
    case SenderDisconnected:
        return { StatusCode::FAILED_PRECONDITION, "Connect to the secret chat before sending" };
    case PeerDisconnected:
        return { StatusCode::FAILED_PRECONDITION, "Your contact is not connected to the secret chat" };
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
