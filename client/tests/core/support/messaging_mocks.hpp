#pragma once

#include "core/ports/driven/local_message_repository.hpp"
#include "core/ports/driven/session_key_reader.hpp"
#include "core/ports/driven/crypto_provider.hpp"
#include "core/ports/driven/file_system.hpp"
#include "core/ports/driven/messaging_service.hpp"
#include "core/ports/driven/event_stream.hpp"

#include <gmock/gmock.h>

namespace client::test::mock
{

using namespace ports;
using namespace ports::driven;

class LocalMessageRepository : public ports::driven::ILocalMessageRepository
{
public:
    MOCK_METHOD((std::expected<void, LocalMessageRepositoryError>), save,
                (const domain::LocalMessage&), (override));
    MOCK_METHOD((std::expected<std::optional<domain::LocalMessage>, LocalMessageRepositoryError>), find_by_id,
                (shd::ChatId, shd::UserId, shd::MessageId), (const, override));
    MOCK_METHOD((std::expected<std::vector<domain::LocalMessage>, LocalMessageRepositoryError>), find_for_chat,
                (shd::ChatId), (const, override));
    MOCK_METHOD((std::expected<std::vector<domain::LocalMessage>, LocalMessageRepositoryError>), read_for_chat,
                (shd::ChatId), (override));
};

class SessionKeyReader : public ports::driven::ISessionKeyReader
{
public:
    MOCK_METHOD(ServerResult<shd::SecureBuffer>, read_key,
                (shd::ChatId), (const, override));
};

class MessageCipher : public ports::driven::IMessageCipher
{
public:
    MOCK_METHOD(ServerResult<CipherChunk>, encrypt,
                (std::span<const std::byte>, const std::optional<shd::InitializationVector>&, bool), (override));
    MOCK_METHOD(ServerResult<CipherChunk>, decrypt,
                (std::span<const std::byte>, const std::optional<shd::InitializationVector>&, bool, std::optional<std::uint32_t>), (override));
};

class CryptoProvider : public ports::driven::ICryptoProvider
{
public:
    MOCK_METHOD(ServerResult<std::unique_ptr<IMessageCipher>>, open,
                (shd::ChatConfig, std::span<const std::byte>), (const, override));
};

class FileSource : public ports::driven::IFileSource
{
public:
    MOCK_METHOD(const std::filesystem::path&, path,
                (), (const, noexcept, override));
    MOCK_METHOD(std::uintmax_t, size,
                (), (const, noexcept, override));
    MOCK_METHOD(ServerResult<FileRead>, read,
                (std::span<std::byte>), (override));
};

class IncomingFile : public ports::driven::IIncomingFile
{
public:
    MOCK_METHOD(ServerResult<void>, append,
                (std::span<const std::byte>), (override));
    MOCK_METHOD(ServerResult<std::filesystem::path>, publish,
                (), (override));
    MOCK_METHOD(void, keep,
                (), (noexcept, override));
};

class FileSystem : public ports::driven::IFileSystem
{
public:
    MOCK_METHOD(ServerResult<std::unique_ptr<IFileSource>>, open_source,
                (const std::filesystem::path&), (const, override));
    MOCK_METHOD(ServerResult<std::unique_ptr<IIncomingFile>>, create_incoming,
                (std::string_view), (const, override));
};

class SendFragment : public ports::driven::ISendFragment
{
public:
    MOCK_METHOD(ServerResult<shd::UserId>, send_fragment,
                (const shd::SessionToken&, const SendFragmentCommand&, std::stop_token), (override));
};

class TransferControl : public ports::driven::ITransferControl
{
public:
    MOCK_METHOD(ServerResult<bool>, file_delivered,
                (const shd::SessionToken&, shd::ChatId, shd::MessageId, std::stop_token), (override));
    MOCK_METHOD(ServerResult<void>, cancel_transfer,
                (const shd::SessionToken&, const CancelTransferCommand&), (override));
    MOCK_METHOD(ServerResult<void>, ack_cancellation,
                (const shd::SessionToken&, const shd::TransferId&), (override));
};

class AckFragment : public ports::driven::IAckFragment
{
public:
    MOCK_METHOD(ServerResult<void>, ack_fragment,
                (const shd::SessionToken&, const AckFragmentCommand&), (override));
};

class SubscribeEvents : public ports::driven::ISubscribeEvents
{
public:
    MOCK_METHOD(ServerResult<std::unique_ptr<IEventSubscription>>, subscribe_events,
                (const shd::SessionToken&, EventStreamCallbacks), (override));
};

} // namespace client::test::mock
