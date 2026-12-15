#include "grpc_event_subscription.hpp"

#include "grpc_request.hpp"

#include <chrono>
#include <limits>
#include <utility>
#include <vector>

namespace client::adapters::driven
{
namespace
{

namespace events = ::messenger::events;
namespace messaging = ::messenger::messaging;

using domain::ServerError;
using domain::ServerErrorKind;
using ports::ServerResult;
using PayloadType = shd::EncryptedFragment::PayloadType;

auto invalid_event()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError{ServerErrorKind::InvalidResponse, "Server returned an invalid event"});
}

auto decode_fragment(const messaging::IncomingFragmentEvent& incoming)
    -> ServerResult<ports::ServerEvent>
{
    if (!incoming.has_fragment()
        || incoming.accepted_at_unix_us() > static_cast<std::uint64_t>(
            std::numeric_limits<shd::TimestampTz::duration::rep>::max()))
    {
        return invalid_event();
    }

    const auto& fragment { incoming.fragment() };
    const auto chat { shd::ChatId::create(fragment.chat_id()) };
    const auto sender { shd::UserId::create(incoming.sender_id()) };
    const auto message { shd::MessageId::create(fragment.message_id()) };
    const auto type { fragment.payload_type() };
    if (!chat || !sender || !message
        || (type != messaging::PAYLOAD_TYPE_TEXT && type != messaging::PAYLOAD_TYPE_FILE))
    {
        return invalid_event();
    }

    std::optional<shd::InitializationVector> iv;
    if (fragment.has_iv())
    {
        const auto bytes { std::as_bytes(std::span{fragment.iv()}) };
        const auto value { shd::InitializationVector::from_bytes(bytes, bytes.size()) };
        if (!value)
        {
            return invalid_event();
        }
        iv.emplace(*value);
    }

    const auto ciphertext { std::as_bytes(std::span{fragment.ciphertext()}) };
    auto decoded {
        shd::EncryptedFragment::create(
            *message,
            *sender,
            *chat,
            shd::TimestampTz::from_epoch_us(incoming.accepted_at_unix_us()),
            std::move(iv),
            fragment.chunk_index(),
            fragment.is_last_chunk(),
            type == messaging::PAYLOAD_TYPE_TEXT ? PayloadType::Text : PayloadType::File,
            std::vector<std::byte>(ciphertext.begin(), ciphertext.end()),
            fragment.has_file_name() ? std::optional<std::string>{fragment.file_name()} : std::nullopt,
            fragment.has_plaintext_size() ? std::optional{fragment.plaintext_size()} : std::nullopt
    )};
    if (!decoded)
    {
        return invalid_event();
    }
    return ports::ServerEvent{std::move(*decoded)};
}

auto decode_event(const events::SubscribeResponse& response) -> ServerResult<ports::ServerEvent>
{
    switch (response.payload_case())
    {
    case events::SubscribeResponse::kPeerJoined:
    {
        const auto& joined { response.peer_joined() };

        const auto chat { shd::ChatId::create(joined.chat_id()) };
        auto key { shd::DhPublicKey::create(std::as_bytes(std::span{joined.peer_dh_public_key()})) };
        if (!chat || !key)
        {
            return invalid_event();
        }

        return ports::ServerEvent{ports::PeerJoined{*chat, std::move(*key)}};
    }
    case events::SubscribeResponse::kChatClosed:
    {
        const auto chat { shd::ChatId::create(response.chat_closed().chat_id()) };
        if (!chat)
        {
            return invalid_event();
        }

        return ports::ServerEvent{ports::ChatClosed{*chat}};
    }
    case events::SubscribeResponse::kFragment:
        return decode_fragment(response.fragment());
    case events::SubscribeResponse::kTransferCancelled:
    {
        const auto& cancelled { response.transfer_cancelled() };
        const auto chat { shd::ChatId::create(cancelled.transfer().chat_id()) };
        const auto sender { shd::UserId::create(cancelled.transfer().sender_id()) };
        const auto message { shd::MessageId::create(cancelled.transfer().message_id()) };
        if (!chat || !sender || !message)
        {
            return invalid_event();
        }
        return ports::ServerEvent{
            shd::TransferCancelled{{*chat, *sender, *message}, cancelled.by_sender(), cancelled.disconnected()}
        };
    }
    case events::SubscribeResponse::PAYLOAD_NOT_SET:
        return invalid_event();
    }
    return invalid_event();
}

} // namespace

GrpcEventSubscription::GrpcEventSubscription(
    const std::shared_ptr<grpc::Channel>& channel,
    const shd::SessionToken& token,
    ports::driven::EventStreamCallbacks callbacks,
    std::chrono::milliseconds ready_timeout, std::chrono::milliseconds reconnect_delay
)
    : token_(token.expose())
    , stub_(events::EventStreamService::NewStub(channel))
    , callbacks_(std::move(callbacks))
    , ready_timeout_(ready_timeout)
    , reconnect_delay_(reconnect_delay)
{}

GrpcEventSubscription::~GrpcEventSubscription()
{
    worker_.request_stop();
    {
        const std::scoped_lock lock { context_mutex_ };
        if (context_)
        {
            context_->TryCancel();
        }
    }
    if (worker_.joinable())
    {
        worker_.join();
    }
}

auto GrpcEventSubscription::start()
    -> ServerResult<void>
{
    std::promise<ServerResult<void>> ready;
    auto result { ready.get_future() };
    worker_ = std::jthread([this, ready{std::move(ready)}](std::stop_token stop) mutable
    {
        read_events(stop, ready);
    });

    if (result.wait_for(ready_timeout_) != std::future_status::ready)
    {
        return std::unexpected(ServerError{ServerErrorKind::StreamNotReady, "Timed out opening the event stream"});
    }
    return result.get();
}

void GrpcEventSubscription::report_error(const ServerError& error) const
{
    if (callbacks_.on_error)
    {
        callbacks_.on_error(error);
    }
}

void GrpcEventSubscription::read_events(std::stop_token stop, std::promise<ServerResult<void>>& ready)
{
    bool first { true };
    while (!stop.stop_requested())
    {
        auto context { std::make_shared<grpc::ClientContext>() };
        detail::attach_token(*context, token_);
        {
            const std::scoped_lock lock { context_mutex_ };
            if (stop.stop_requested())
            {
                return;
            }
            context_ = context;
        }
        auto reader { stub_->Subscribe(context.get(), events::SubscribeRequest{}) };
        reader->WaitForInitialMetadata();
        const auto& metadata { context->GetServerInitialMetadata() };
        const auto marker { metadata.find("subscription-ready") };
        const bool subscribed { marker != metadata.end() && marker->second == "1" };
        if (subscribed)
        {
            if (first)
            {
                ready.set_value({});
                first = false;
            }
            events::SubscribeResponse response;
            while (!stop.stop_requested() && reader->Read(&response))
            {
                const auto event { decode_event(response) };
                if (!event)
                {
                    report_error(event.error());
                }
                else if (!callbacks_.on_event(*event))
                {
                    context->TryCancel();
                    break;
                }
            }
        }
        const auto status { reader->Finish() };
        if (first)
        {
            ready.set_value(std::unexpected(status.ok()
                ? ServerError{ServerErrorKind::StreamNotReady, "Missing event stream readiness metadata"}
                : detail::to_server_error(status)));
            return;
        }
        if (stop.stop_requested())
        {
            return;
        }
        if (!status.ok() && status.error_code() != grpc::StatusCode::CANCELLED)
        {
            report_error(detail::to_server_error(status));
        }
        if (status.error_code() == grpc::StatusCode::UNAUTHENTICATED
            || status.error_code() == grpc::StatusCode::PERMISSION_DENIED)
        {
            return;
        }
        std::this_thread::sleep_for(reconnect_delay_);
    }
}

} // namespace client::adapters::driven
