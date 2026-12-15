#pragma once

#include "core/ports/driven/crypto_provider.hpp"
#include "core/ports/driven/file_system.hpp"
#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driven/local_message_repository.hpp"
#include "core/ports/driven/messaging_service.hpp"
#include "core/ports/driven/session_key_reader.hpp"
#include "core/ports/driving/messaging_service.hpp"

#include <chrono>

namespace client::app
{

class SendMessageUseCase final : public ports::driving::ISendMessage
{
public:
    struct Settings
    {
        std::size_t file_chunk_bytes;
        std::chrono::milliseconds queue_retry_timeout;
        std::chrono::milliseconds queue_retry_interval;
        std::chrono::milliseconds delivery_poll_interval;
    };

    SendMessageUseCase(
        ports::driven::ILocalChatRepository& chats,
        ports::driven::ILocalMessageRepository& messages,
        const ports::driven::ISessionKeyReader& keys,
        const ports::driven::ICryptoProvider& crypto,
        const ports::driven::IFileSystem& files,
        ports::driven::ISendFragment& fragments,
        ports::driven::ITransferControl& transfers,
        Settings settings
    );

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        const ports::driving::SendMessageCommand& command,
        const ports::driving::SendOptions& options = {}
    ) -> ports::ServerResult<shd::MessageId> override;

private:
    ports::driven::ILocalChatRepository& chats_;
    ports::driven::ILocalMessageRepository& messages_;
    const ports::driven::ISessionKeyReader& keys_;
    const ports::driven::ICryptoProvider& crypto_;
    const ports::driven::IFileSystem& files_;
    ports::driven::ISendFragment& fragments_;
    ports::driven::ITransferControl& transfers_;
    Settings settings_;
};

} // namespace client::app
