#include "chat_profile.hpp"

#include "adapters/driven/crypto/crypto_provider.hpp"
#include "adapters/driven/crypto/secret_service_key_store.hpp"
#include "adapters/driven/filesystem/local_file_system.hpp"
#include "adapters/driven/sqlite/sqlite_chat_database.hpp"
#include "adapters/driven/sqlite/sqlite_local_chat_repository.hpp"
#include "adapters/driven/sqlite/sqlite_local_message_repository.hpp"
#include "core/application/chat/chat_key_exchange.hpp"
#include "core/application/chat/close_chat_use_case.hpp"
#include "core/application/chat/connect_to_chat_use_case.hpp"
#include "core/application/chat/create_chat_use_case.hpp"
#include "core/application/chat/get_my_chats_use_case.hpp"
#include "core/application/chat/local_chat_sync.hpp"
#include "core/application/messaging/subscribe_events_use_case.hpp"
#include "core/application/messaging/receive_message_use_case.hpp"
#include "core/application/messaging/get_chat_history_use_case.hpp"
#include "core/application/messaging/send_message_use_case.hpp"

#include <SQLiteCpp/Exception.h>

#include <utility>

namespace client::app
{
namespace
{

class ChatProfile final : public ports::driving::IChatSession
{
public:
    ChatProfile(
        const ChatProfilePorts& dependencies,
        const std::string& path,
        std::string identity,
        const Config& config
    )
        : repository(path)
        , messages(path)
        , files(std::filesystem::path{path}.replace_extension(".files"))
        , key_store(std::move(identity))
        , keys(repository, key_store)
        , sync(dependencies.get_my_chats, repository)
        , create(dependencies.create_chat, sync)
        , connect(dependencies.connect_to_chat, sync, keys)
        , close(dependencies.close_chat, sync, keys)
        , get_chats(sync, keys)
        , send(repository, messages, keys, crypto, files, dependencies.send_fragment, dependencies.transfers,
            {config.file_chunk_bytes, config.queue_retry_timeout, config.queue_retry_interval, config.delivery_poll_interval})
        , receive(repository, messages, keys, crypto, files, dependencies.transfers)
        , history(messages)
        , subscribe(dependencies.subscribe_events, sync, keys, receive, dependencies.ack_fragment, dependencies.transfers)
    {}

    [[nodiscard]] auto chat_use_cases()
        -> ports::driving::ChatUseCases override
    {
        return {create, connect, close, get_chats, subscribe, send, history, receive};
    }

private:
    adapters::driven::SqliteLocalChatRepository repository;
    adapters::driven::SqliteLocalMessageRepository messages;
    adapters::driven::LocalFileSystem files;
    adapters::driven::CryptoProvider crypto;
    adapters::driven::SecretServiceKeyStore key_store;
    ChatKeyExchange keys;
    LocalChatSync sync;
    CreateChatUseCase create;
    ConnectToChatUseCase connect;
    CloseChatUseCase close;
    GetMyChatsUseCase get_chats;
    SendMessageUseCase send;
    ReceiveMessageUseCase receive;
    GetChatHistoryUseCase history;
    SubscribeEventsUseCase subscribe;
};

} // namespace

auto open_chat_session(
    const ChatProfilePorts& dependencies,
    const Config& config,
    std::string_view login
)
    -> ports::ServerResult<std::unique_ptr<ports::driving::IChatSession>>
{
    auto path { adapters::driven::initialize_chat_database(config.data_directory, login) };
    if (!path)
    {
        return std::unexpected(std::move(path.error()));
    }

    try
    {
        std::error_code error;
        const auto identity { std::filesystem::canonical(*path, error) };
        if (error)
        {
            return std::unexpected(domain::ServerError{
                domain::ServerErrorKind::LocalStorage, "Could not resolve the local chat profile"
            });
        }
        std::unique_ptr<ports::driving::IChatSession> profile {
            std::make_unique<ChatProfile>(dependencies, *path, identity.string(), config)
        };
        return profile;
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::LocalStorage, "Could not open the local chat repository"
        });
    }
}

} // namespace client::app
