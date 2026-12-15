#include "rabbitmq_message_broker.hpp"

#include "adapters/encrypted_fragment_proto.hpp"
#include "core/ports/driven/logger.hpp"

#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>

#include <array>
#include <chrono>
#include <format>
#include <map>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace server::adapters::driven
{
namespace
{

using ports::driven::BrokerError;
using ports::driven::CancelTransferError;
using ports::driven::FileDeliveryState;
using ports::driven::FragmentId;

constexpr amqp_channel_t channel { 1 };
auto to_timeval(std::chrono::milliseconds duration) noexcept
    -> timeval
{
    const auto seconds { std::chrono::duration_cast<std::chrono::seconds>(duration) };
    const auto remainder { std::chrono::duration_cast<std::chrono::microseconds>(duration - seconds) };

    return { seconds.count(), remainder.count() };
}

constexpr std::int32_t queue_capacity { 32 };

auto as_amqp_bytes(std::string_view text) noexcept
    -> amqp_bytes_t
{
    return { text.size(), const_cast<char*>(text.data()) };
}

auto decode_fragment(amqp_bytes_t body)
    -> std::optional<shd::EncryptedFragment>
{
    namespace pb = messenger::messaging;
    using PayloadType = shd::EncryptedFragment::PayloadType;

    constexpr auto max_body { shd::EncryptedFragment::max_payload_bytes + 1024 };

    pb::IncomingFragmentEvent incoming;
    if (body.len > max_body || !incoming.ParseFromArray(body.bytes, static_cast<int>(body.len))
        || !incoming.has_fragment())
    {
        return std::nullopt;
    }

    const auto& fragment { incoming.fragment() };
    const auto sender { shd::UserId::create(incoming.sender_id()) };
    const auto chat { shd::ChatId::create(fragment.chat_id()) };
    const auto message { shd::MessageId::create(fragment.message_id()) };
    const auto type { fragment.payload_type() };
    if (!sender || !chat || !message || (type != pb::PAYLOAD_TYPE_TEXT && type != pb::PAYLOAD_TYPE_FILE))
    {
        return std::nullopt;
    }

    std::optional<shd::InitializationVector> iv;
    if (fragment.has_iv())
    {
        const auto bytes { std::as_bytes(std::span{ fragment.iv() }) };
        const auto parsed { shd::InitializationVector::from_bytes(bytes, bytes.size()) };
        if (!parsed) return std::nullopt;
        iv = *parsed;
    }

    const auto ciphertext { std::as_bytes(std::span{ fragment.ciphertext() }) };
    auto decoded {
        shd::EncryptedFragment::create(
            *message,
            *sender,
            *chat,
            shd::TimestampTz::from_epoch_us(incoming.accepted_at_unix_us()),
            iv,
            fragment.chunk_index(),
            fragment.is_last_chunk(),
            (type == pb::PAYLOAD_TYPE_TEXT) ? PayloadType::Text : PayloadType::File,
            { ciphertext.begin(), ciphertext.end() },
            fragment.has_file_name() ? std::optional{ fragment.file_name() } : std::nullopt,
            fragment.has_plaintext_size() ? std::optional{ fragment.plaintext_size() } : std::nullopt
    )};
    if (!decoded) return std::nullopt;
    return std::move(*decoded);
}

struct ConnectionDeleter
{
    void operator()(amqp_connection_state_t connection) const noexcept
    {
        amqp_destroy_connection(connection);
    }
};

struct Message
{
    amqp_message_t value;

    ~Message()
    {
        amqp_destroy_message(&value);
    }
};

auto transfer_id(const FragmentId& id) -> shd::TransferId
{
    return { id.chat_id, id.sender_id, id.message_id };
}

} // namespace

struct RabbitMqMessageBroker::Impl
{
    struct Delivery
    {
        FragmentId id;
        std::uint64_t tag;
        bool last_file_fragment;
    };

    enum class Notice
    {
        None,
        Pending,
        Claimed
    };

    struct Transfer
    {
        shd::UserId recipient;
        std::optional<std::uint32_t> final_acknowledged {};
        bool cancelled {};
        bool disconnected {};
        Notice sender_notice {};
        Notice recipient_notice {};
    };

    Impl(
        Config settings,
        ports::driven::ILogger& diagnostics
    )
        : config(std::move(settings))
        , logger(diagnostics)
    {}

    void reset() noexcept
    {
        connection.reset();
        queues.clear();
        claimed.clear();
        retry_after = std::chrono::steady_clock::now() + config.reconnect_delay;
    }

    auto ensure_connection()
        -> bool
    {
        if (connection)
        {
            return true;
        }
        if (std::chrono::steady_clock::now() < retry_after)
        {
            return false;
        }

        connection.reset(amqp_new_connection());
        if (connection)
        {
            const auto timeout { to_timeval(config.rpc_timeout) };
            const auto handshake_timeout { to_timeval(config.handshake_timeout) };
            auto* state { connection.get() };
            auto* socket { amqp_tcp_socket_new(state) };
            if (socket && amqp_set_handshake_timeout(state, &handshake_timeout) == AMQP_STATUS_OK
                && amqp_set_rpc_timeout(state, &timeout) == AMQP_STATUS_OK
                && amqp_socket_open_noblock(socket, config.host.c_str(), config.port, &timeout) == AMQP_STATUS_OK
                && amqp_login(state, config.vhost.c_str(), 0, AMQP_DEFAULT_FRAME_SIZE, 15, AMQP_SASL_METHOD_PLAIN,
                    config.user.c_str(), config.password.c_str()).reply_type == AMQP_RESPONSE_NORMAL
                && amqp_channel_open(state, channel)
                && amqp_confirm_select(state, channel))
            {
                return true;
            }
        }
        reset();

        logger.error("Could not open the RabbitMQ connection or channel");
        return false;
    }

    auto declare_queue(
        shd::UserId recipient,
        const std::string& name
    )
        -> bool
    {
        if (!ensure_connection())
        {
            return false;
        }
        if (queues.contains(recipient))
        {
            return true;
        }

        std::array<amqp_table_entry_t, 2> settings {};
        settings[0].key = amqp_cstring_bytes("x-max-length");
        settings[0].value.kind = AMQP_FIELD_KIND_I32;
        settings[0].value.value.i32 = queue_capacity;
        settings[1].key = amqp_cstring_bytes("x-overflow");
        settings[1].value.kind = AMQP_FIELD_KIND_UTF8;
        settings[1].value.value.bytes = amqp_cstring_bytes("reject-publish");

        const amqp_table_t arguments { static_cast<int>(settings.size()), settings.data() };
        if (!amqp_queue_declare(connection.get(), channel, as_amqp_bytes(name), 0, 1, 0, 0, arguments))
        {
            reset();
            logger.error("Could not declare RabbitMQ queue {}", name);
            return false;
        }

        queues.insert(recipient);
        return true;
    }

    // One AMQP channel serves concurrent gRPC calls. All access is under mutex.
    Config config;
    ports::driven::ILogger& logger;
    std::mutex mutex;
    std::unique_ptr<amqp_connection_state_t_, ConnectionDeleter> connection;
    std::chrono::steady_clock::time_point retry_after {};
    std::unordered_set<shd::UserId> queues;
    std::unordered_map<shd::UserId, Delivery> claimed;
    std::map<shd::TransferId, Transfer> transfers;
    std::size_t unacknowledged_notices {};

    static auto queue_name(shd::UserId recipient)
        -> std::string
    {
        return std::format("messenger.fragments.{}", recipient.value());
    }

    auto settle(std::uint64_t tag, bool requeue) noexcept
        -> bool
    {
        const auto status {
            requeue
                ? amqp_basic_reject(connection.get(), channel, tag, 1)
                : amqp_basic_ack(connection.get(), channel, tag, 0)
        };
        if (status == AMQP_STATUS_OK)
        {
            return true;
        }
        reset();
        return false;
    }

    auto cancel(
        const shd::TransferId& id,
        Transfer& transfer,
        bool notify_sender,
        bool notify_recipient
    )
        -> void
    {
        transfer.cancelled = true;
        if (notify_sender)
        {
            transfer.sender_notice = Notice::Pending;
            ++unacknowledged_notices;
        }
        if (notify_recipient)
        {
            transfer.recipient_notice = Notice::Pending;
            ++unacknowledged_notices;
        }

        const auto delivery { claimed.find(transfer.recipient) };
        if (delivery != claimed.end() && transfer_id(delivery->second.id) == id
            && settle(delivery->second.tag, false))
        {
            claimed.erase(delivery);
        }
    }
};

RabbitMqMessageBroker::RabbitMqMessageBroker(
    Config config,
    ports::driven::ILogger& logger
)
    : impl_(std::make_unique<Impl>(std::move(config), logger))
{}

RabbitMqMessageBroker::~RabbitMqMessageBroker() = default;

auto RabbitMqMessageBroker::enqueue(
    shd::UserId recipient,
    shd::EncryptedFragment fragment
)
    -> std::expected<void, BrokerError>
{
    auto& impl { *impl_ };
    const auto encoded { encode_fragment(fragment).SerializeAsString() };
    const auto name { Impl::queue_name(recipient) };
    const shd::TransferId id { fragment.chat_id(), fragment.sender_id(), fragment.message_id() };

    const std::scoped_lock lock { impl.mutex };

    auto transfer { impl.transfers.find(id) };
    if (transfer != impl.transfers.end() && transfer->second.cancelled)
    {
        return std::unexpected(BrokerError::Cancelled);
    }
    if (!impl.declare_queue(recipient, name))
    {
        return std::unexpected(BrokerError::Unavailable);
    }

    if (fragment.payload_type() == shd::EncryptedFragment::PayloadType::File)
    {
        impl.transfers.try_emplace(id, Impl::Transfer{.recipient = recipient});
    }
    auto* state { impl.connection.get() };
    amqp_maybe_release_buffers(state);
    if (amqp_basic_publish(state, channel, amqp_empty_bytes, as_amqp_bytes(name),
            1, 0, nullptr, as_amqp_bytes(encoded)) != AMQP_STATUS_OK)
    {
        impl.reset();
        return std::unexpected(BrokerError::Unavailable);
    }

    const auto timeout { to_timeval(impl.config.rpc_timeout) };
    amqp_publisher_confirm_t confirm {};
    if (amqp_publisher_confirm_wait(state, &timeout, &confirm).reply_type != AMQP_RESPONSE_NORMAL
        || confirm.channel != channel)
    {
        impl.reset();
        return std::unexpected(BrokerError::Unavailable);
    }
    if (confirm.method == AMQP_BASIC_NACK_METHOD)
    {
        return std::unexpected(BrokerError::Full);
    }
    if (confirm.method != AMQP_BASIC_ACK_METHOD)
    {
        impl.reset();
        return std::unexpected(BrokerError::Unavailable);
    }

    return {};
}

auto RabbitMqMessageBroker::claim_next(shd::UserId recipient)
    -> std::optional<shd::EncryptedFragment>
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    if (impl.claimed.contains(recipient)) return std::nullopt;
    const auto name { Impl::queue_name(recipient) };
    if (!impl.declare_queue(recipient, name)) return std::nullopt;

    // Bound a poll even when all ready fragments were cancelled.
    for (auto index { 0 }; index < queue_capacity; ++index)
    {
        auto* state { impl.connection.get() };
        amqp_maybe_release_buffers(state);
        const auto reply { amqp_basic_get(state, channel, as_amqp_bytes(name), 0) };
        if (reply.reply_type != AMQP_RESPONSE_NORMAL)
        {
            impl.reset();
            return std::nullopt;
        }
        if (reply.reply.id == AMQP_BASIC_GET_EMPTY_METHOD)
        {
            return std::nullopt;
        }
        if (reply.reply.id != AMQP_BASIC_GET_OK_METHOD)
        {
            impl.reset();
            return std::nullopt;
        }

        const auto tag { static_cast<const amqp_basic_get_ok_t*>(reply.reply.decoded)->delivery_tag };
        amqp_message_t received {};
        if (amqp_read_message(state, channel, &received, 0).reply_type != AMQP_RESPONSE_NORMAL)
        {
            impl.reset();
            return std::nullopt;
        }
        Message message { received };

        try
        {
            auto fragment { decode_fragment(message.value.body) };
            if (!fragment)
            {
                if (!impl.settle(tag, false)) return std::nullopt;
                impl.logger.error("Discarded an invalid fragment from RabbitMQ queue {}", name);
                continue;
            }

            const FragmentId id {
                fragment->chat_id(),
                fragment->sender_id(),
                fragment->message_id(),
                fragment->chunk_index()
            };
            const bool is_file { fragment->payload_type() == shd::EncryptedFragment::PayloadType::File };
            if (is_file)
            {
                auto& transfer { impl.transfers.try_emplace(
                    transfer_id(id), Impl::Transfer{ .recipient = recipient }).first->second };
                if (transfer.cancelled || transfer.final_acknowledged)
                {
                    if (!impl.settle(tag, false)) return std::nullopt;
                    continue;
                }
            }
            impl.claimed.emplace(recipient, Impl::Delivery{ id, tag, is_file && fragment->is_last_chunk() });
            return fragment;
        }
        catch (...)
        {
            impl.reset();
            throw;
        }
    }
    return std::nullopt;
}

auto RabbitMqMessageBroker::acknowledge(
    shd::UserId recipient,
    const FragmentId& id
)
    -> bool
{
    auto& impl { *impl_ };
    const std::scoped_lock lock { impl.mutex };
    const auto transfer { impl.transfers.find(transfer_id(id)) };
    if (transfer != impl.transfers.end() && transfer->second.recipient == recipient
        && (transfer->second.cancelled || transfer->second.final_acknowledged == id.chunk_index))
    {
        return true;
    }

    const auto delivery { impl.claimed.find(recipient) };
    if (delivery == impl.claimed.end() || transfer_id(delivery->second.id) != transfer_id(id)
        || delivery->second.id.chunk_index != id.chunk_index)
    {
        return false;
    }
    if (!impl.settle(delivery->second.tag, false)) return false;
    if (transfer != impl.transfers.end() && delivery->second.last_file_fragment)
    {
        transfer->second.final_acknowledged = id.chunk_index;
    }
    impl.claimed.erase(delivery);
    return true;
}

auto RabbitMqMessageBroker::cancel_file(
    const shd::TransferId& id,
    shd::UserId recipient,
    bool by_sender
)
    -> std::expected<void, CancelTransferError>
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    auto found { impl.transfers.find(id) };
    if (found == impl.transfers.end())
    {
        if (!by_sender) return std::unexpected(CancelTransferError::NotFound);
        found = impl.transfers.try_emplace(id, Impl::Transfer{.recipient = recipient}).first;
    }

    auto& transfer { found->second };
    if (transfer.recipient != recipient) return std::unexpected(CancelTransferError::NotFound);
    if (transfer.cancelled) return {};
    if (transfer.final_acknowledged)
    {
        return std::unexpected(CancelTransferError::Finished);
    }

    impl.cancel(id, transfer, !by_sender, by_sender);
    return {};
}

auto RabbitMqMessageBroker::cancel_files_for_disconnect(
    shd::ChatId chat,
    shd::UserId user
)
    -> void
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    for (auto& [id, transfer] : impl.transfers)
    {
        if (id.chat == chat && (id.sender == user || transfer.recipient == user)
            && !transfer.cancelled && !transfer.final_acknowledged)
        {
            transfer.disconnected = true;
            impl.cancel(id, transfer, true, true);
        }
    }
}

auto RabbitMqMessageBroker::file_delivery(const shd::TransferId& id)
    -> std::optional<FileDeliveryState>
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    const auto found { impl.transfers.find(id) };
    if (found == impl.transfers.end()) return std::nullopt;

    const auto& transfer { found->second };
    if (transfer.disconnected) return FileDeliveryState::Disconnected;
    if (transfer.cancelled) return FileDeliveryState::Cancelled;
    if (transfer.final_acknowledged) return FileDeliveryState::Delivered;

    return FileDeliveryState::Pending;
}

auto RabbitMqMessageBroker::claim_cancellation(shd::UserId user)
    -> std::optional<shd::TransferCancelled>
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    if (impl.unacknowledged_notices == 0)
    {
        return std::nullopt;
    }

    for (auto& [id, transfer] : impl.transfers)
    {
        if (user != id.sender && user != transfer.recipient)
        {
            continue;
        }

        const bool to_recipient { user == transfer.recipient };
        auto& notice { to_recipient ? transfer.recipient_notice : transfer.sender_notice };
        if (notice == Impl::Notice::Pending)
        {
            notice = Impl::Notice::Claimed;
            return shd::TransferCancelled { id, to_recipient, transfer.disconnected };
        }
    }
    return std::nullopt;
}

auto RabbitMqMessageBroker::acknowledge_cancellation(
    shd::UserId user,
    const shd::TransferId& id
)
    -> bool
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    const auto found { impl.transfers.find(id) };
    if (found == impl.transfers.end()) return false;

    auto& transfer { found->second };
    if (!transfer.cancelled || (user != id.sender && user != transfer.recipient))
    {
        return false;
    }

    auto& notice { user == transfer.recipient ? transfer.recipient_notice : transfer.sender_notice };
    if (notice == Impl::Notice::Claimed)
    {
        --impl.unacknowledged_notices;
        notice = Impl::Notice::None;
    }
    return notice == Impl::Notice::None;
}

auto RabbitMqMessageBroker::release(shd::UserId recipient)
    -> void
{
    auto& impl { *impl_ };

    const std::scoped_lock lock { impl.mutex };

    const auto delivery { impl.claimed.find(recipient) };
    if (delivery != impl.claimed.end() && impl.settle(delivery->second.tag, true))
    {
        impl.claimed.erase(delivery);
    }

    if (impl.unacknowledged_notices == 0) return;
    for (auto& [id, transfer] : impl.transfers)
    {
        if (recipient != id.sender && recipient != transfer.recipient) continue;
        auto& notice { recipient == transfer.recipient ? transfer.recipient_notice : transfer.sender_notice };
        if (notice == Impl::Notice::Claimed)
        {
            notice = Impl::Notice::Pending;
        }
    }
}

} // namespace server::adapters::driven
