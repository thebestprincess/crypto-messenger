#include "receive_message_use_case.hpp"

#include <algorithm>

namespace client::app
{
namespace
{

using domain::LocalMessage;
using domain::ServerError;
using domain::ServerErrorKind;
using MessageError = ports::driven::LocalMessageRepositoryError;

auto reject(std::string message)
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, std::move(message) });
}

auto storage_failure(std::string message)
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError { ServerErrorKind::LocalStorage, std::move(message) });
}

} // namespace

ReceiveMessageUseCase::ReceiveMessageUseCase(
    ports::driven::ILocalChatRepository& chats,
    ports::driven::ILocalMessageRepository& messages,
    const ports::driven::ISessionKeyReader& keys,
    const ports::driven::ICryptoProvider& crypto,
    const ports::driven::IFileSystem& files,
    ports::driven::ITransferControl& control
)
    : chats_(chats)
    , messages_(messages)
    , keys_(keys)
    , crypto_(crypto)
    , files_(files)
    , control_(control)
{}

auto ReceiveMessageUseCase::open_cipher(
    shd::ChatId chat,
    shd::ChatConfig config
) const
    -> ports::ServerResult<std::unique_ptr<ports::driven::IMessageCipher>>
{
    const auto key { keys_.read_key(chat) };
    if (!key)
    {
        return std::unexpected(key.error());
    }
    return crypto_.open(config, key->span());
}

auto ReceiveMessageUseCase::execute(
    const shd::EncryptedFragment& fragment,
    const ports::ProgressReporter& progress,
    const ConfirmFinalFragment& confirm_final
)
    -> Result
{
    const std::scoped_lock lock { mutex_ };
    const MessageKey key { fragment.chat_id(), fragment.sender_id(), fragment.message_id() };
    bool retry_final {};
    const auto confirm = [&]
    {
        auto result { confirm_final() };
        retry_final = !result && result.error().kind != ServerErrorKind::TransferCancelled;
        return result;
    };
    auto result { receive(key, fragment, progress, confirm) };
    if (!result && !retry_final && result.error().kind != ServerErrorKind::LocalStorage)
    {
        const auto file { transfers_.find(key) };
        if (file != transfers_.end())
        {
            if (progress && result.error().kind != ServerErrorKind::TransferCancelled)
            {
                progress({fragment.chat_id(), fragment.message_id(), fragment.sender_id(), file->second.name,
                    ports::TransferPhase::Failed, file->second.received, std::nullopt});
            }
            transfers_.erase(file);
        }
    }
    return result;
}

auto ReceiveMessageUseCase::receive(
    const MessageKey& key,
    const shd::EncryptedFragment& fragment,
    const ports::ProgressReporter& progress,
    const ConfirmFinalFragment& confirm_final
)
    -> Result
{
    const auto chat { chats_.find_by_id(fragment.chat_id()) };
    if (!chat)
    {
        return storage_failure("Could not read the chat for the received message");
    }
    if (!*chat || (**chat).state() != domain::LocalChat::State::Active
        || (**chat).peer() != fragment.sender_id())
    {
        return reject("Discarded a message from an inactive chat or unexpected sender");
    }
    const auto config { (**chat).config() };
    if (!shd::EncryptedFragment::valid_ciphertext_size(
            config, fragment.is_last_chunk(), fragment.payload().size(), fragment.plaintext_size()))
    {
        return reject("Invalid ciphertext size or Zeros padding metadata");
    }
    const auto expected_iv_size { fragment.chunk_index() == 0
        ? shd::get_iv_size_bytes(config.algorithm(), config.mode()) : 0UZ };
    const auto& iv { fragment.iv() };
    if ((iv ? iv->size() : 0UZ) != expected_iv_size)
    {
        return reject("Invalid initial IV in the received fragment");
    }

    if (const auto current { transfers_.find(key) }; current != transfers_.end())
    {
        if (fragment.payload_type() != shd::EncryptedFragment::PayloadType::File)
        {
            return reject("Payload type changed during a file transfer");
        }
        auto result { accept_file_chunk(current->second, fragment, progress, confirm_final) };
        if (current->second.final_confirmed)
        {
            transfers_.erase(current);
        }
        return result;
    }
    const auto saved { messages_.find_by_id(fragment.chat_id(), fragment.sender_id(), fragment.message_id()) };
    if (!saved)
    {
        return saved.error() == MessageError::StorageFailure
            ? storage_failure("Could not check the local message history")
            : reject("Incoming message ID cannot be read from local history");
    }
    if (*saved)
    {
        return std::nullopt;
    }
    if (fragment.chunk_index() != 0)
    {
        return reject("Discarded a file chunk whose transfer no longer exists");
    }

    auto cipher { open_cipher(fragment.chat_id(), config) };
    if (!cipher)
    {
        return std::unexpected(cipher.error());
    }
    if (fragment.payload_type() == shd::EncryptedFragment::PayloadType::Text)
    {
        auto plaintext { (*cipher)->decrypt(fragment.payload(), iv, true, fragment.plaintext_size()) };
        if (!plaintext)
        {
            return std::unexpected(plaintext.error());
        }
        if (plaintext->bytes.empty())
        {
            return reject("Received empty message text");
        }
        std::string text { reinterpret_cast<const char*>(plaintext->bytes.data()), plaintext->bytes.size() };
        if (text.contains('\0'))
        {
            return reject("Received invalid message text");
        }
        return save(fragment, fragment.timestamp(), std::move(text));
    }

    auto file { files_.create_incoming(*fragment.file_name()) };
    if (!file)
    {
        return std::unexpected(file.error());
    }
    auto entry { transfers_.try_emplace(key, FileTransfer {
        std::move(*cipher), std::move(*file), iv, fragment.timestamp(), *fragment.file_name()
    }).first };
    auto result { accept_file_chunk(entry->second, fragment, progress, confirm_final) };
    if (entry->second.final_confirmed)
    {
        transfers_.erase(entry);
    }
    return result;
}

auto ReceiveMessageUseCase::accept_file_chunk(
    FileTransfer& file,
    const shd::EncryptedFragment& fragment,
    const ports::ProgressReporter& progress,
    const ConfirmFinalFragment& confirm_final
)
    -> Result
{
    if (fragment.chunk_index() < file.next_index)
    {
        if (fragment.is_last_chunk())
        {
            return reject("Final file fragment has an already processed index");
        }
        return std::nullopt;
    }
    if (fragment.chunk_index() != file.next_index || (file.last_written && !fragment.is_last_chunk()))
    {
        return reject("File fragments arrived out of order");
    }
    if (!file.last_written)
    {
        const auto report = [&](ports::TransferPhase phase)
        {
            if (progress)
            {
                progress({fragment.chat_id(), fragment.message_id(), fragment.sender_id(), file.name,
                    phase, file.received, std::nullopt});
            }
        };
        report(ports::TransferPhase::Decrypting);
        auto plaintext { file.cipher->decrypt(
            fragment.payload(), file.state, fragment.is_last_chunk(), fragment.plaintext_size()) };
        if (!plaintext)
        {
            return std::unexpected(plaintext.error());
        }
        if (const auto written { file.file->append(plaintext->bytes) }; !written)
        {
            return std::unexpected(written.error());
        }
        file.received += plaintext->bytes.size();
        report(ports::TransferPhase::Receiving);
        if (!fragment.is_last_chunk())
        {
            file.state = plaintext->next_state;
            ++file.next_index;
            return std::nullopt;
        }
        file.last_written = true;
    }
    const auto path { file.file->publish() };
    if (!path)
    {
        return std::unexpected(path.error());
    }
    // Keep the published file provisional until the server accepts the final ACK.
    const auto confirmed { confirm_final() };
    if (!confirmed)
    {
        return std::unexpected(confirmed.error());
    }
    file.final_confirmed = true;
    auto result { save(fragment, file.sent_at, *path) };
    if ((result && *result) || (!result && result.error().kind == ServerErrorKind::LocalStorage))
    {
        file.file->keep();
    }
    return result;
}

auto ReceiveMessageUseCase::save(
    const shd::EncryptedFragment& fragment,
    shd::TimestampTz sent_at,
    LocalMessage::Payload payload
)
    -> Result
{
    auto message {
        LocalMessage::create(
            fragment.message_id(),
            fragment.sender_id(),
            fragment.chat_id(),
            std::min(sent_at, shd::TimestampTz::now()),
            std::move(payload),
            LocalMessage::Direction::Incoming
        )
    };
    if (!message)
    {
        return reject("Received message cannot be stored");
    }
    const auto saved { messages_.save(*message) };
    if (saved)
    {
        return std::optional<LocalMessage>{std::move(*message)};
    }
    if (saved.error() == MessageError::AlreadyExists)
    {
        return std::nullopt;
    }
    return saved.error() == MessageError::StorageFailure
        ? storage_failure("Could not save the received message")
        : reject("Received message is no longer valid for this chat");
}

void ReceiveMessageUseCase::discard_for_chat(shd::ChatId chat)
{
    const std::scoped_lock lock { mutex_ };
    std::erase_if(transfers_, [chat](const auto& entry) { return std::get<0>(entry.first) == chat; });
}

auto ReceiveMessageUseCase::cancel_incoming(
    const shd::SessionToken& token,
    const shd::TransferId& id
)
    -> ports::ServerResult<void>
{
    const std::scoped_lock lock { mutex_ };
    const auto active { transfers_.find({id.chat, id.sender, id.message}) };
    if (active == transfers_.end())
    {
        return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "The file transfer has already ended" });
    }
    const auto cancelled { control_.cancel_transfer(token, {id.chat, id.message, id.sender}) };
    if (cancelled)
    {
        transfers_.erase(active);
    }
    return cancelled;
}

void ReceiveMessageUseCase::discard(const shd::TransferId& id)
{
    const std::scoped_lock lock { mutex_ };
    transfers_.erase({id.chat, id.sender, id.message});
}

} // namespace client::app
