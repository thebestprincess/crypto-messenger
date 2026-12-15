#ifndef CLIENT_PORTS_DTO_SERVER_DTOS_HPP
#define CLIENT_PORTS_DTO_SERVER_DTOS_HPP

#include "core/domain/chat/local_chat.hpp"
#include "core/domain/chat/local_message.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/driven/progress_reporter.hpp"
#include "shared/dh_public_key.hpp"
#include "shared/encrypted_fragment.hpp"
#include "shared/transfer_id.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace client::ports
{

template <typename T>
using ServerResult = std::expected<T, domain::ServerError>;

struct RegisterCommand
{
    std::string login;
    std::string password;
};

struct LoginCommand
{
    std::string login;
    std::string password;
};

struct FriendInfo
{
    shd::UserId user_id;
    std::string login;
};

struct PendingRequest
{
    shd::FriendshipId friendship_id;
    shd::UserId sender_id;
    std::string sender_login;
};

struct CreateChatCommand
{
    shd::UserId peer;
    std::string name;
    shd::ChatConfig config;
};

struct ConnectToChatCommand
{
    shd::ChatId chat;
    shd::DhPublicKey dh_public_key;
};

struct ChatConnection
{
    domain::LocalChat::State state;
    std::optional<shd::DhPublicKey> peer_dh_public_key;
};

struct ConnectToChatResult
{
    domain::LocalChat::State state;
    bool key_ready {};
};

struct ChatSummary
{
    shd::ChatId chat;
    shd::UserId peer;
    std::string name;
    domain::LocalChat::State state;
    shd::ChatConfig config;
    std::uint64_t unread_count{};
};

struct SendFragmentCommand
{
    shd::ChatId chat;
    shd::MessageId message;
    std::uint32_t chunk_index{};
    bool is_last_chunk{};
    shd::EncryptedFragment::PayloadType payload_type;
    std::optional<shd::InitializationVector> iv;
    std::span<const std::byte> ciphertext;
    std::optional<std::string_view> file_name {};
    std::optional<std::uint32_t> plaintext_size {};
};

struct AckFragmentCommand
{
    shd::ChatId chat;
    shd::UserId sender;
    shd::MessageId message;
    std::uint32_t chunk_index;
    bool final_file_chunk {};
};

struct CancelTransferCommand
{
    shd::ChatId chat;
    shd::MessageId message;
    std::optional<shd::UserId> sender;
};

struct PeerJoined
{
    shd::ChatId chat;
    shd::DhPublicKey peer_dh_public_key;
};

struct ChatClosed
{
    shd::ChatId chat;
};

using ServerEvent = std::variant<PeerJoined, ChatClosed, shd::EncryptedFragment, shd::TransferCancelled>;

struct EventCallbacks
{
    // Called on the stream worker. Callbacks must not throw or destroy the subscription.
    std::function<void(const ServerEvent&)> on_event;
    std::function<void(const domain::ServerError&)> on_error;
    std::function<void(const domain::LocalMessage&)> on_message {};
    ProgressReporter on_progress {};
};

class IEventSubscription
{
public:
    // Destruction cancels the stream and waits for callbacks to finish.
    virtual ~IEventSubscription() = default;
};

} // namespace client::ports

#endif // CLIENT_PORTS_DTO_SERVER_DTOS_HPP
