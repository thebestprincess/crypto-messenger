#pragma once

#include "core/ports/driven/crypto_provider.hpp"
#include "core/ports/driven/file_system.hpp"
#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driven/local_message_repository.hpp"
#include "core/ports/driven/session_key_reader.hpp"
#include "core/ports/driven/messaging_service.hpp"
#include "core/ports/driving/messaging_service.hpp"

#include <functional>
#include <map>
#include <mutex>
#include <tuple>

namespace client::app
{

class ReceiveMessageUseCase final : public ports::driving::ICancelIncomingTransfer
{
public:
    using ConfirmFinalFragment = std::function<ports::ServerResult<void>()>;

    ReceiveMessageUseCase(
        ports::driven::ILocalChatRepository& chats,
        ports::driven::ILocalMessageRepository& messages,
        const ports::driven::ISessionKeyReader& keys,
        const ports::driven::ICryptoProvider& crypto,
        const ports::driven::IFileSystem& files,
        ports::driven::ITransferControl& control
    );

    [[nodiscard]]
    auto execute(
        const shd::EncryptedFragment& fragment,
        const ports::ProgressReporter& progress,
        const ConfirmFinalFragment& confirm_final
    ) -> ports::ServerResult<std::optional<domain::LocalMessage>>;

    [[nodiscard]]
    auto cancel_incoming(
        const shd::SessionToken& token,
        const shd::TransferId& id
    ) -> ports::ServerResult<void> override;

    void discard(const shd::TransferId& id);
    void discard_for_chat(shd::ChatId chat);

private:
    using MessageKey = std::tuple<shd::ChatId, shd::UserId, shd::MessageId>;
    using Result = ports::ServerResult<std::optional<domain::LocalMessage>>;

    struct FileTransfer
    {
        std::unique_ptr<ports::driven::IMessageCipher> cipher;
        std::unique_ptr<ports::driven::IIncomingFile> file;
        std::optional<shd::InitializationVector> state;
        shd::TimestampTz sent_at;
        std::string name;
        std::uint64_t received {};
        std::uint32_t next_index {};
        bool last_written {};
        bool final_confirmed {};
    };

    [[nodiscard]]
    auto open_cipher(
        shd::ChatId chat,
        shd::ChatConfig config
    ) const -> ports::ServerResult<std::unique_ptr<ports::driven::IMessageCipher>>;
    [[nodiscard]]
    auto receive(
        const MessageKey& key,
        const shd::EncryptedFragment& fragment,
        const ports::ProgressReporter& progress,
        const ConfirmFinalFragment& confirm_final
    ) -> Result;

    [[nodiscard]]
    auto accept_file_chunk(
        FileTransfer& file,
        const shd::EncryptedFragment& fragment,
        const ports::ProgressReporter& progress,
        const ConfirmFinalFragment& confirm_final
    ) -> Result;

    [[nodiscard]]
    auto save(
        const shd::EncryptedFragment& fragment,
        shd::TimestampTz sent_at,
        domain::LocalMessage::Payload payload
    ) -> Result;

    ports::driven::ILocalChatRepository& chats_;
    ports::driven::ILocalMessageRepository& messages_;
    const ports::driven::ISessionKeyReader& keys_;
    const ports::driven::ICryptoProvider& crypto_;
    const ports::driven::IFileSystem& files_;
    ports::driven::ITransferControl& control_;
    std::mutex mutex_;
    std::map<MessageKey, FileTransfer> transfers_;
};

} // namespace client::app
