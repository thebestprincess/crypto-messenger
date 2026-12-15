#include "messaging_grpc_client.hpp"

#include "grpc_request.hpp"

namespace client::adapters::driven
{

namespace
{

namespace messaging = ::messenger::messaging;

using ports::ServerResult;
using detail::call;
using detail::completed;
using domain::ServerError;
using domain::ServerErrorKind;

auto to_proto(shd::EncryptedFragment::PayloadType type)
    -> std::optional<messaging::PayloadType>
{
    using enum shd::EncryptedFragment::PayloadType;
    switch (type)
    {
    case Text:
        return messaging::PAYLOAD_TYPE_TEXT;
    case File:
        return messaging::PAYLOAD_TYPE_FILE;
    }
    return std::nullopt;
}

} // namespace

MessagingGrpcClient::MessagingGrpcClient(
    const std::shared_ptr<grpc::Channel>& channel,
    std::chrono::milliseconds timeout
)
    : timeout_(timeout)
    , stub_(messaging::MessageService::NewStub(channel))
{}

auto MessagingGrpcClient::send_fragment(
    const shd::SessionToken& token,
    const ports::SendFragmentCommand& command,
    std::stop_token stop
)
    -> ServerResult<shd::UserId>
{
    const auto payload_type { to_proto(command.payload_type) };
    if (!payload_type)
    {
        return std::unexpected(ServerError{ServerErrorKind::InvalidRequest, "Invalid fragment payload type"});
    }

    messaging::SendFragmentRequest request;
    auto& fragment { *request.mutable_fragment() };
    fragment.set_chat_id(command.chat.value());
    fragment.set_message_id(command.message.value());
    fragment.set_chunk_index(command.chunk_index);
    fragment.set_is_last_chunk(command.is_last_chunk);
    fragment.set_payload_type(*payload_type);
    if (command.iv)
    {
        const auto bytes { command.iv->bytes() };
        fragment.set_iv(bytes.data(), bytes.size());
    }
    fragment.set_ciphertext(command.ciphertext.data(), command.ciphertext.size());
    if (command.file_name)
    {
        fragment.set_file_name(command.file_name->data(), command.file_name->size());
    }
    if (command.plaintext_size)
    {
        fragment.set_plaintext_size(*command.plaintext_size);
    }
    auto result { call(timeout_, *stub_, &messaging::MessageService::Stub::SendFragment, request, &token, stop) };
    if (!result && result.error().remote_status == grpc::StatusCode::RESOURCE_EXHAUSTED)
    {
        result.error().kind = ServerErrorKind::QueueFull;
    }
    else if (!result && result.error().remote_status == grpc::StatusCode::CANCELLED)
    {
        result.error().kind = ServerErrorKind::TransferCancelled;
    }
    return result.and_then([](const messaging::SendFragmentResponse& response)
    {
        return detail::response_id<shd::UserId>(response.sender_id());
    });
}

auto MessagingGrpcClient::cancel_transfer(
    const shd::SessionToken& token,
    const ports::CancelTransferCommand& command
)
    -> ServerResult<void>
{
    messaging::CancelTransferRequest request;
    request.set_chat_id(command.chat.value());
    request.set_message_id(command.message.value());
    if (command.sender)
    {
        request.set_sender_id(command.sender->value());
    }
    return completed(call(timeout_, *stub_, &messaging::MessageService::Stub::CancelTransfer, request, &token));
}

auto MessagingGrpcClient::file_delivered(
    const shd::SessionToken& token,
	 shd::ChatId chat,
	 shd::MessageId message,
	 std::stop_token stop
)
    -> ServerResult<bool>
{
    messaging::GetFileDeliveryRequest request;
    request.set_chat_id(chat.value());
    request.set_message_id(message.value());
    auto result { call(timeout_, *stub_, &messaging::MessageService::Stub::GetFileDelivery, request, &token, stop) };
    if (!result && result.error().remote_status == grpc::StatusCode::CANCELLED)
    {
        result.error().kind = ServerErrorKind::TransferCancelled;
    }
    return result.transform([](const messaging::GetFileDeliveryResponse& response) { return response.delivered(); });
}

auto MessagingGrpcClient::ack_cancellation(
    const shd::SessionToken& token,
    const shd::TransferId& id
)
    -> ServerResult<void>
{
    messaging::AckTransferCancellationRequest request;
    auto* transfer { request.mutable_transfer() };
    transfer->set_chat_id(id.chat.value());
    transfer->set_sender_id(id.sender.value());
    transfer->set_message_id(id.message.value());
    return completed(call(timeout_, *stub_, &messaging::MessageService::Stub::AckTransferCancellation, request, &token));
}

auto MessagingGrpcClient::ack_fragment(
    const shd::SessionToken& token,
    const ports::AckFragmentCommand& command
)
    -> ServerResult<void>
{
    messaging::AckFragmentRequest request;
    request.set_chat_id(command.chat.value());
    request.set_sender_id(command.sender.value());
    request.set_message_id(command.message.value());
    request.set_chunk_index(command.chunk_index);

    auto response { call(timeout_, *stub_, &messaging::MessageService::Stub::AckFragment, request, &token) };
    if (command.final_file_chunk && !response
        && (response.error().remote_status == grpc::StatusCode::UNAVAILABLE
            || response.error().remote_status == grpc::StatusCode::DEADLINE_EXCEEDED))
    {
        response = call(timeout_, *stub_, &messaging::MessageService::Stub::AckFragment, request, &token);
    }
    if (!response) return std::unexpected(response.error());
    if (response->cancelled())
    {
        return std::unexpected(ServerError{ServerErrorKind::TransferCancelled, "File transfer cancelled"});
    }
    return {};
}

} // namespace client::adapters::driven
