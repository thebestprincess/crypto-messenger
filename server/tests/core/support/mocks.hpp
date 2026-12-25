#pragma once

#include "core/ports/driven/chat_connection_registry.hpp"
#include "core/ports/driven/event_publisher.hpp"
#include "core/ports/driven/friendship_repository.hpp"
#include "core/ports/driven/logger.hpp"
#include "core/ports/driven/message_broker.hpp"
#include "core/ports/driven/password_hasher.hpp"
#include "core/ports/driven/secret_chat_repository.hpp"
#include "core/ports/driven/token_service.hpp"
#include "core/ports/driven/user_repository.hpp"

#include <gmock/gmock.h>

namespace server::test
{

using namespace ports::driven;

class MockUserRepository : public IUserRepository
{
public:
    MOCK_METHOD((std::expected<shd::UserId, domain::RepoError>), save, (const domain::User&), (override));
    MOCK_METHOD((std::expected<std::optional<domain::User>, domain::RepoError>), find_by_id, (shd::UserId), (const, override));
    MOCK_METHOD((std::expected<std::optional<domain::User>, domain::RepoError>), find_by_login, (const domain::Login&), (const, override));
    MOCK_METHOD((std::expected<bool, domain::RepoError>), remove, (shd::UserId), (override));
};

class MockFriendshipRepository : public IFriendshipRepository
{
public:
    MOCK_METHOD((std::expected<shd::FriendshipId, domain::RepoError>), save, (const domain::Friendship&), (override));
    MOCK_METHOD((std::expected<std::optional<domain::Friendship>, domain::RepoError>), find_by_id, (shd::FriendshipId), (const, override));
    MOCK_METHOD((std::expected<bool, domain::RepoError>), remove, (shd::FriendshipId), (override));
    MOCK_METHOD((std::expected<std::optional<domain::Friendship>, domain::RepoError>), find_between, (shd::UserId, shd::UserId), (const, override));
    MOCK_METHOD((std::expected<std::vector<domain::Friendship>, domain::RepoError>), find_all_accepted_for, (shd::UserId), (const, override));
    MOCK_METHOD((std::expected<std::vector<ports::FriendInfoDto>, domain::RepoError>), find_friends_for, (shd::UserId), (const, override));
    MOCK_METHOD((std::expected<std::vector<ports::PendingRequestDto>, domain::RepoError>), find_all_pending_for, (shd::UserId), (const, override));
    MOCK_METHOD((std::expected<shd::FriendshipId, domain::RepoError>), create_or_reopen_pending, (shd::UserId, shd::UserId), (override));
};

class MockSecretChatRepository : public ISecretChatRepository
{
public:
    MOCK_METHOD((std::expected<shd::ChatId, domain::RepoError>), save, (const domain::SecretChat&), (override));
    MOCK_METHOD((std::expected<std::optional<domain::SecretChat>, domain::RepoError>), find_by_id, (shd::ChatId), (const, override));
    MOCK_METHOD((std::expected<void, domain::RepoError>), update, (const domain::SecretChat&, domain::SecretChat::State), (override));
    MOCK_METHOD((std::expected<std::vector<ports::ChatSummaryDto>, domain::RepoError>), find_summaries_for, (shd::UserId), (const, override));
};

class MockPasswordHasher : public IPasswordHasher
{
public:
    MOCK_METHOD((std::expected<domain::PasswordHash, PasswordHasherError>), hash, (std::string_view), (const, override));
    MOCK_METHOD(bool, verify, (std::string_view, const domain::PasswordHash&), (const, override));
};

class MockSessionTokenService : public ISessionTokenService
{
public:
    MOCK_METHOD((std::expected<std::string, domain::AuthError>), issue_token, (shd::UserId), (override));
    MOCK_METHOD((std::expected<shd::UserId, domain::AuthError>), verify_token, (std::string_view), (const, override));
};

class MockChatConnectionRegistry : public IChatConnectionRegistry
{
public:
    MOCK_METHOD((std::expected<bool, domain::RegistryError>), attach, (shd::ChatId, shd::UserId), (override));
    MOCK_METHOD((std::expected<bool, domain::RegistryError>), detach, (shd::ChatId, shd::UserId), (override));
    MOCK_METHOD((std::expected<bool, domain::RegistryError>), detach_all, (shd::ChatId), (override));
    MOCK_METHOD((std::expected<bool, domain::RegistryError>), is_attached, (shd::ChatId, shd::UserId), (const, override));
};

class MockMessageBroker : public IMessageBroker
{
public:
    MOCK_METHOD((std::expected<void, BrokerError>), enqueue, (shd::UserId, shd::EncryptedFragment), (override));
    MOCK_METHOD(std::optional<shd::EncryptedFragment>, claim_next, (shd::UserId), (override));
    MOCK_METHOD(bool, acknowledge, (shd::UserId, const FragmentId&), (override));
    MOCK_METHOD((std::expected<void, CancelTransferError>), cancel_file, (const shd::TransferId&, shd::UserId, bool), (override));
    MOCK_METHOD(void, cancel_files_for_disconnect, (shd::ChatId, shd::UserId), (override));
    MOCK_METHOD(std::optional<FileDeliveryState>, file_delivery, (const shd::TransferId&), (override));
    MOCK_METHOD(std::optional<shd::TransferCancelled>, claim_cancellation, (shd::UserId), (override));
    MOCK_METHOD(bool, acknowledge_cancellation, (shd::UserId, const shd::TransferId&), (override));
    MOCK_METHOD(void, release, (shd::UserId), (override));
};

class MockEventPublisher : public IEventPublisher
{
public:
    MOCK_METHOD(void, publish, (Event), (override));
};

class MockLogger : public ILogger
{
public:
    MOCK_METHOD(void, log_info, (std::string_view), (override));
    MOCK_METHOD(void, log_error, (std::string_view), (override));
};

} // namespace server::test
