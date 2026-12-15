#include "subscribe_events_use_case.hpp"

#include "core/application/chat/local_chat_sync.hpp"
#include "core/ports/driven/event_stream.hpp"
#include "core/ports/driven/messaging_service.hpp"
#include "receive_message_use_case.hpp"

#include <utility>

namespace client::app
{
namespace
{

auto handle_fragment(
    const shd::EncryptedFragment& fragment,
    const shd::SessionToken& token,
    ReceiveMessageUseCase& receive,
    ports::driven::IAckFragment& ack,
    const ports::EventCallbacks& callbacks
)
    -> bool
{
    bool attempted_final_ack {};
    const bool final_file_chunk { fragment.is_last_chunk()
        && fragment.payload_type() == shd::EncryptedFragment::PayloadType::File };
    const auto acknowledge = [&]
    {
        return ack.ack_fragment(token, {
            fragment.chat_id(), fragment.sender_id(), fragment.message_id(), fragment.chunk_index(), final_file_chunk
        });
    };
    const auto processed { receive.execute(fragment, callbacks.on_progress, [&]
    {
        attempted_final_ack = true;
        return acknowledge();
    }) };
    if (!processed)
    {
        if (processed.error().kind == domain::ServerErrorKind::TransferCancelled)
        {
            return true;
        }
        if (callbacks.on_error)
        {
            callbacks.on_error(processed.error());
        }
        if (attempted_final_ack || processed.error().kind == domain::ServerErrorKind::LocalStorage)
        {
            return false;
        }
    }
    const auto acknowledged { attempted_final_ack ? ports::ServerResult<void>{} : acknowledge() };
    if (processed && *processed && callbacks.on_message)
    {
        callbacks.on_message(**processed);
    }
    if (!acknowledged && acknowledged.error().kind == domain::ServerErrorKind::TransferCancelled)
    {
        receive.discard({fragment.chat_id(), fragment.sender_id(), fragment.message_id()});
        return true;
    }
    if (!acknowledged && callbacks.on_error)
    {
        callbacks.on_error(acknowledged.error());
    }
    return acknowledged.has_value();
}

auto process_event(
    const ports::ServerEvent& event,
    const shd::SessionToken& token,
    LocalChatSync& chats,
    ports::driving::IChatKeyExchange& keys
)
    -> ports::ServerResult<bool>
{
    using State = domain::LocalChat::State;
    const auto* joined { std::get_if<ports::PeerJoined>(&event) };
    const auto* closed { std::get_if<ports::ChatClosed>(&event) };
    if (!joined && !closed)
    {
        return true;
    }

    const auto synced {
        chats.update_state(token, joined ? joined->chat : closed->chat, joined ? State::Active : State::Closed)
    };
    if (!synced)
    {
        return std::unexpected(synced.error());
    }
    if (!joined)
    {
        return true;
    }
    if (*synced == State::Closed)
    {
        if (const auto erased { keys.close(joined->chat) }; !erased)
        {
            return std::unexpected(erased.error());
        }
        return false;
    }

    auto completed { keys.complete(joined->chat, joined->peer_dh_public_key) };
    if (!completed && completed.error().kind == domain::ServerErrorKind::ChatClosed)
    {
        return false;
    }
    return completed;
}

} // namespace

SubscribeEventsUseCase::SubscribeEventsUseCase(
    ports::driven::ISubscribeEvents& remote,
    LocalChatSync& chats,
    ports::driving::IChatKeyExchange& keys,
    ReceiveMessageUseCase& receive,
    ports::driven::IAckFragment& ack,
    ports::driven::ITransferControl& transfers
)
    : remote_(remote)
    , chats_(chats)
    , keys_(keys)
    , receive_(receive)
    , ack_(ack)
    , transfers_(transfers)
{}

auto SubscribeEventsUseCase::execute(
    const shd::SessionToken& token,
    ports::EventCallbacks callbacks
)
    -> ports::ServerResult<std::unique_ptr<ports::IEventSubscription>>
{
    if (!callbacks.on_event)
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::InvalidRequest,
            "Missing event callback"
        });
    }
    auto session { std::make_shared<const shd::SessionToken>(token.expose()) };
    auto handle_event {
        [&chats = chats_, &keys = keys_, &receive = receive_, &ack = ack_, &transfers = transfers_,
         session{ std::move(session) }, callbacks](const ports::ServerEvent& event)
        {
            if (const auto* fragment { std::get_if<shd::EncryptedFragment>(&event) })
            {
                return handle_fragment(*fragment, *session, receive, ack, callbacks);
            }
            if (const auto* cancelled { std::get_if<shd::TransferCancelled>(&event) })
            {
                if (cancelled->by_sender)
                {
                    receive.discard(cancelled->transfer);
                }
                callbacks.on_event(event);
                const auto acknowledged { transfers.ack_cancellation(*session, cancelled->transfer) };
                if (!acknowledged && callbacks.on_error)
                {
                    callbacks.on_error(acknowledged.error());
                }
                return acknowledged.has_value();
            }
            if (const auto* closed { std::get_if<ports::ChatClosed>(&event) })
            {
                receive.discard_for_chat(closed->chat);
                if (const auto erased { keys.close(closed->chat) }; !erased && callbacks.on_error)
                {
                    callbacks.on_error(erased.error());
                }
            }
            const auto deliver { process_event(event, *session, chats, keys) };
            if (!deliver && callbacks.on_error)
            {
                callbacks.on_error(deliver.error());
            }
            else if (deliver && *deliver)
            {
                callbacks.on_event(event);
            }
            return true;
        }
    };

    return remote_.subscribe_events(token, { std::move(handle_event), std::move(callbacks.on_error) });
}

} // namespace client::app
