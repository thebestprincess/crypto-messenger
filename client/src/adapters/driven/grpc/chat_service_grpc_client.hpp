#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_SECRET_CHAT_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_SECRET_CHAT_GRPC_CLIENT_HPP

#include "core/ports/driven/chat_service.hpp"
#include "secret_chat.grpc.pb.h"

#include <grpcpp/channel.h>

#include <chrono>
#include <memory>
#include <vector>

namespace client::adapters::driven
{

class SecretChatGrpcClient final
    : public ports::driven::ICreateChat
    , public ports::driven::IConnectToChat
    , public ports::driven::IDisconnectFromChat
    , public ports::driven::ICloseChat
    , public ports::driven::IGetMyChats
{
public:
    explicit SecretChatGrpcClient(
        const std::shared_ptr<grpc::Channel>& channel,
        std::chrono::milliseconds timeout
    );

    [[nodiscard]] auto create_chat(
        const shd::SessionToken& token,
        const ports::CreateChatCommand& command
    ) -> ports::ServerResult<shd::ChatId> override;

    [[nodiscard]] auto connect_to_chat(
        const shd::SessionToken& token,
        const ports::ConnectToChatCommand& command
    ) -> ports::ServerResult<ports::ChatConnection> override;

    [[nodiscard]] auto disconnect_from_chat(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ports::ServerResult<void> override;

    [[nodiscard]] auto close_chat(
        const shd::SessionToken& token,
        shd::ChatId chat
    ) -> ports::ServerResult<void> override;

    [[nodiscard]] auto get_my_chats(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::ChatSummary>> override;

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<messenger::secret_chat::SecretChatService::Stub> stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_SECRET_CHAT_GRPC_CLIENT_HPP
