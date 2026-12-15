#include "send_message_use_case.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <limits>
#include <thread>

namespace client::app
{
namespace
{

using domain::ServerError;
using domain::ServerErrorKind;
using ports::ServerResult;
using Fragment = shd::EncryptedFragment;

auto cancelled()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError { ServerErrorKind::TransferCancelled, "File transfer cancelled" });
}

auto generate_message_id()
    -> ServerResult<shd::MessageId>
{
    const auto random { shd::InitializationVector::generate(sizeof(std::uint64_t)) };
    if (!random)
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not generate a message ID" });
    }
    std::uint64_t value {};
    std::memcpy(&value, random->bytes().data(), sizeof(value));
    value &= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    if (value == 0)
    {
        value = 1;
    }
    return *shd::MessageId::create(value);
}

auto send_with_backpressure(
    ports::driven::ISendFragment& remote,
    const shd::SessionToken& token,
    const ports::SendFragmentCommand& command,
    std::stop_token stop,
    const SendMessageUseCase::Settings& settings
)
    -> ServerResult<shd::UserId>
{
    const auto deadline { std::chrono::steady_clock::now() + settings.queue_retry_timeout };
    while (!stop.stop_requested())
    {
        auto result { remote.send_fragment(token, command, stop) };
        if (result || result.error().kind != ServerErrorKind::QueueFull
            || std::chrono::steady_clock::now() >= deadline)
        {
            return result;
        }
        std::this_thread::sleep_for(settings.queue_retry_interval);
    }
    return cancelled();
}

auto save_outgoing(
    ports::driven::ILocalMessageRepository& messages,
    shd::MessageId id,
    shd::UserId sender,
    shd::ChatId chat,
    shd::TimestampTz started,
    domain::LocalMessage::Payload payload
)
    -> ServerResult<shd::MessageId>
{
    const auto message { domain::LocalMessage::create(
        id, sender, chat, started, std::move(payload), domain::LocalMessage::Direction::Outgoing) };
    if (!message || !messages.save(*message))
    {
        return std::unexpected(ServerError {
            ServerErrorKind::LocalStorage, "Server accepted the message, but saving it to local history failed"
        });
    }
    return id;
}

} // namespace

SendMessageUseCase::SendMessageUseCase(
    ports::driven::ILocalChatRepository& chats,
    ports::driven::ILocalMessageRepository& messages,
    const ports::driven::ISessionKeyReader& keys,
    const ports::driven::ICryptoProvider& crypto,
    const ports::driven::IFileSystem& files,
    ports::driven::ISendFragment& fragments,
    ports::driven::ITransferControl& transfers,
    Settings settings
)
    : chats_(chats)
    , messages_(messages)
    , keys_(keys)
    , crypto_(crypto)
    , files_(files)
    , fragments_(fragments)
    , transfers_(transfers)
    , settings_(settings)
{}

auto SendMessageUseCase::execute(
    const shd::SessionToken& token,
    const ports::driving::SendMessageCommand& command,
    const ports::driving::SendOptions& options
)
    -> ServerResult<shd::MessageId>
{
    const auto stored { chats_.find_by_id(command.chat) };
    if (!stored)
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not read the local chat" });
    }
    if (!*stored || (**stored).state() != domain::LocalChat::State::Active)
    {
        return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Choose an active chat" });
    }
    const auto config { (**stored).config() };
    auto key { keys_.read_key(command.chat) };
    if (!key)
    {
        return std::unexpected(key.error());
    }
    auto cipher { crypto_.open(config, key->span()) };
    key = shd::SecureBuffer{};
    if (!cipher)
    {
        return std::unexpected(cipher.error());
    }
    std::optional<shd::InitializationVector> state;
    if (const auto iv_size { shd::get_iv_size_bytes(config.algorithm(), config.mode()) }; iv_size != 0)
    {
        auto initial_iv { shd::InitializationVector::generate(iv_size) };
        while (config.mode() == shd::Mode::RandomDelta && initial_iv
            && std::ranges::all_of(initial_iv->bytes().subspan(shd::get_block_size_bytes(config.algorithm())),
                                   [](std::byte byte) { return byte == std::byte{}; }))
        {
            initial_iv = shd::InitializationVector::generate(iv_size);
        }
        if (!initial_iv)
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Could not generate the initial IV" });
        }
        state = *initial_iv;
    }
    const auto id { generate_message_id() };
    if (!id)
    {
        return std::unexpected(id.error());
    }
    const auto started { shd::TimestampTz::now() };
    std::optional<ports::FileProgress> progress;
    const auto report = [&](ports::TransferPhase phase)
    {
        if (progress && options.progress)
        {
            progress->phase = phase;
            options.progress(*progress);
        }
    };
    auto send = [&](std::span<const std::byte> bytes, Fragment::PayloadType type, std::uint32_t index,
                    bool last, std::optional<std::string_view> name) -> ServerResult<shd::UserId>
    {
        if (options.stop.stop_requested())
        {
            return cancelled();
        }
        if (!Fragment::valid_metadata(type, index, last, name))
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Invalid outgoing fragment metadata" });
        }
        if (bytes.empty() && config.pad() == shd::Padding::None)
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "The selected mode cannot send an empty file" });
        }
        report(ports::TransferPhase::Encrypting);
        auto encrypted { (*cipher)->encrypt(bytes, state, last) };
        if (!encrypted)
        {
            return std::unexpected(encrypted.error());
        }
        report(ports::TransferPhase::Sending);
        auto result { send_with_backpressure(fragments_, token, {
            .chat = command.chat,
            .message = *id,
            .chunk_index = index,
            .is_last_chunk = last,
            .payload_type = type,
            .iv = index == 0 ? state : std::nullopt,
            .ciphertext = encrypted->bytes,
            .file_name = name,
            .plaintext_size = last && config.pad() == shd::Padding::Zeros
                ? std::optional{static_cast<std::uint32_t>(bytes.size())} : std::nullopt
        }, options.stop, settings_) };
        if (result)
        {
            state = encrypted->next_state;
            if (progress)
            {
                progress->processed += bytes.size();
                report(ports::TransferPhase::Sending);
            }
        }
        return result;
    };

    if (const auto* text { std::get_if<domain::PlainText>(&command.payload) })
    {
        if (text->value().empty() || text->value().contains('\0'))
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Enter nonempty text without NUL bytes" });
        }
        const auto sender { send(text->bytes(), Fragment::PayloadType::Text, 0, true, {}) };
        if (!sender)
        {
            return std::unexpected(sender.error());
        }
        return save_outgoing(messages_, *id, *sender, command.chat, started, std::string{text->value()});
    }

    auto source { files_.open_source(std::get<std::filesystem::path>(command.payload)) };
    if (!source)
    {
        return std::unexpected(source.error());
    }
    const auto file_name { (*source)->path().filename().string() };
    progress.emplace(ports::FileProgress { command.chat, *id, {}, file_name,
        ports::TransferPhase::Encrypting, 0, (*source)->size() });
    const auto stop_transfer = [&]() -> ServerResult<shd::MessageId>
    {
        const auto stopped { transfers_.cancel_transfer(token, {command.chat, *id, {}}) };
        if (!stopped)
        {
            return std::unexpected(stopped.error());
        }
        return cancelled();
    };
    std::vector<std::byte> buffer(settings_.file_chunk_bytes);
    for (std::uint32_t index { 0 }; ; ++index)
    {
        if (options.stop.stop_requested())
        {
            return stop_transfer();
        }
        const auto read { (*source)->read(buffer) };
        if (!read)
        {
            if (index != 0)
            {
                (void)transfers_.cancel_transfer(token, {command.chat, *id, {}});
            }
            return std::unexpected(read.error());
        }
        const auto sender { send(std::span<const std::byte>{buffer}.first(read->size), Fragment::PayloadType::File,
            index, read->last, index == 0 ? std::optional<std::string_view>{file_name} : std::nullopt) };
        if (!sender)
        {
            if (options.stop.stop_requested())
            {
                return stop_transfer();
            }
            if (sender.error().kind != ServerErrorKind::TransferCancelled
                && (index != 0 || sender.error().kind == ServerErrorKind::RemoteFailure))
            {
                (void)transfers_.cancel_transfer(token, {command.chat, *id, {}});
            }
            return std::unexpected(sender.error());
        }
        if (read->last)
        {
            report(ports::TransferPhase::AwaitingDelivery);
            while (!options.stop.stop_requested())
            {
                const auto delivered { transfers_.file_delivered(token, command.chat, *id, options.stop) };
                if (!delivered)
                {
                    if (options.stop.stop_requested()) return stop_transfer();
                    return std::unexpected(delivered.error());
                }
                if (*delivered)
                {
                    return save_outgoing(messages_, *id, *sender, command.chat, started, (*source)->path());
                }
                std::this_thread::sleep_for(settings_.delivery_poll_interval);
            }
            return stop_transfer();
        }
    }
}

} // namespace client::app
