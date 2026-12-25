#pragma once

#include "core/ports/driven/chat_service.hpp"
#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driven/session_key_store.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"

#include <gmock/gmock.h>

namespace client::test::mock
{

using namespace ports;
using namespace ports::driven;

class CreateChat : public ports::driven::ICreateChat
{
public:
    MOCK_METHOD(ServerResult<shd::ChatId>, create_chat,
                (const shd::SessionToken&, const CreateChatCommand&), (override));
};

class ConnectToChat : public ports::driven::IConnectToChat
{
public:
    MOCK_METHOD(ServerResult<ChatConnection>, connect_to_chat,
                (const shd::SessionToken&, const ConnectToChatCommand&), (override));
};

class DisconnectFromChat : public ports::driven::IDisconnectFromChat
{
public:
    MOCK_METHOD(ServerResult<void>, disconnect_from_chat,
                (const shd::SessionToken&, shd::ChatId), (override));
};

class CloseChat : public ports::driven::ICloseChat
{
public:
    MOCK_METHOD(ServerResult<void>, close_chat,
                (const shd::SessionToken&, shd::ChatId), (override));
};

class GetMyChats : public ports::driven::IGetMyChats
{
public:
    MOCK_METHOD(ServerResult<std::vector<ChatSummary>>, get_my_chats,
                (const shd::SessionToken&), (override));
};

class LocalChatRepository : public ports::driven::ILocalChatRepository
{
public:
    MOCK_METHOD((std::expected<void, LocalChatRepositoryError>), save,
                (const domain::LocalChat&), (override));
    MOCK_METHOD((std::expected<std::optional<domain::LocalChat>, LocalChatRepositoryError>), find_by_id,
                (shd::ChatId), (const, override));
    MOCK_METHOD((std::expected<std::vector<domain::LocalChat>, LocalChatRepositoryError>), find_all,
                (), (const, override));
    MOCK_METHOD((std::expected<void, LocalChatRepositoryError>), update,
                (const domain::LocalChat&, const domain::LocalChat&), (override));
};

class SessionKeyStore : public ports::driven::ISessionKeyStore
{
public:
    MOCK_METHOD(ServerResult<std::optional<StoredChatKeys>>, load,
                (shd::ChatId), (override));
    MOCK_METHOD(ServerResult<void>, save,
                (shd::ChatId, const StoredChatKeys&), (override));
    MOCK_METHOD(ServerResult<void>, erase,
                (shd::ChatId), (override));
};

class ChatKeyExchange : public ports::driving::IChatKeyExchange
{
public:
    MOCK_METHOD(ServerResult<shd::DhPublicKey>, prepare,
                (shd::ChatId), (override));
    MOCK_METHOD(ServerResult<bool>, complete,
                (shd::ChatId, const shd::DhPublicKey&), (override));
    MOCK_METHOD(bool, has_key,
                (shd::ChatId), (const, override));
    MOCK_METHOD(ServerResult<void>, close,
                (shd::ChatId), (override));
};

} // namespace client::test::mock
