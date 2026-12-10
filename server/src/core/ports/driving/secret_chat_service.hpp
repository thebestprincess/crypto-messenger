#ifndef SERVER_PORTS_DRIVING_SECRET_CHAT_SERVICE_HPP
#define SERVER_PORTS_DRIVING_SECRET_CHAT_SERVICE_HPP

#include "core/domain/shared/errors.hpp"
#include "core/ports/dto/secret_chat_dtos.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <optional>
#include <vector>
#include <string>

namespace server::ports::driving
{

struct CreateChatRequest
{
    shd::UserId caller;
    shd::UserId peer;
    std::string name;
    ChatConfig config;
};
struct CreateChatResponse
{
    shd::ChatId chat;
};

class ICreateChat
{
public:
    virtual ~ICreateChat() = default;
    virtual auto execute(const CreateChatRequest& cmd)
        -> std::expected<CreateChatResponse, domain::ChatError> = 0;
};


struct ConnectToChatRequest
{
    shd::UserId caller;
    shd::ChatId chat;
    std::vector<std::byte> dh_public_key;
};
struct ConnectToChatResponse
{
    ChatState state;
    std::optional<std::vector<std::byte>> peer_dh_public_key; // If peer has already connected
};

class IConnectToChat
{
public:
    virtual ~IConnectToChat() = default;
    virtual auto execute(const ConnectToChatRequest& cmd)
        -> std::expected<ConnectToChatResponse, domain::ChatError> = 0;
};


struct CloseChatRequest
{
    shd::UserId caller;
    shd::ChatId chat_id;
};
struct CloseChatResponse {};

class ICloseChat
{
public:
    virtual ~ICloseChat() = default;
    virtual auto execute(const CloseChatRequest& cmd)
        -> std::expected<CloseChatResponse, domain::ChatError> = 0;
};


struct GetMyChatsRequest
{
    shd::UserId caller;
};
struct GetMyChatsResponse
{
    std::vector<ChatSummaryDto> chats;
};

class IGetMyChats
{
public:
    virtual ~IGetMyChats() = default;
    virtual auto execute(const GetMyChatsRequest& cmd)
        -> std::expected<GetMyChatsResponse, domain::ChatError> = 0;
};


struct DisconnectFromChatRequest
{
    shd::UserId caller;
    shd::ChatId chat_id;
};
struct DisconnectFromChatResponse {};

class IDisconnectFromChat
{
public:
    virtual ~IDisconnectFromChat() = default;

    [[nodiscard]]
    virtual auto execute(const DisconnectFromChatRequest& cmd)
        -> std::expected<DisconnectFromChatResponse, domain::ChatError> = 0;
};

} // namespace server::ports::driving

#endif // SERVER_PORTS_DRIVING_SECRET_CHAT_SERVICE_HPP
