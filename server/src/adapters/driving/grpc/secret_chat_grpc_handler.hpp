#ifndef SERVER_ADAPTERS_DRIVING_SECRET_CHAT_GRPC_HANDLER_HPP
#define SERVER_ADAPTERS_DRIVING_SECRET_CHAT_GRPC_HANDLER_HPP

#include "core/ports/driving/secret_chat_service.hpp"
#include "core/ports/driven/token_service.hpp"

#include "secret_chat.pb.h"
#include "secret_chat.grpc.pb.h"

#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

class SecretChatGrpcHandler : public messenger::secret_chat::SecretChatService::Service
{
public:
    SecretChatGrpcHandler(
        ports::driven::ISessionTokenService& token_service,
        ports::driving::ICreateChat& create_chat_uc,
        ports::driving::IConnectToChat& connect_to_chat_uc,
        ports::driving::ICloseChat& close_chat_uc,
        ports::driving::IGetMyChats& get_my_chats_uc,
        ports::driving::IDisconnectFromChat& disconnect_from_chat_uc
    );

    auto CreateChat(
        grpc::ServerContext* context,
        const messenger::secret_chat::CreateChatRequest* req,
        messenger::secret_chat::CreateChatResponse* resp
    ) -> grpc::Status override;

    auto ConnectToChat(
        grpc::ServerContext* context,
        const messenger::secret_chat::ConnectToChatRequest* req,
        messenger::secret_chat::ConnectToChatResponse* resp
    ) -> grpc::Status override;

    auto CloseChat(
        grpc::ServerContext* context,
        const messenger::secret_chat::CloseChatRequest* req,
        messenger::secret_chat::CloseChatResponse* resp
    ) -> grpc::Status override;

    auto GetMyChats(
        grpc::ServerContext* context,
        const messenger::secret_chat::GetMyChatsRequest* req,
        messenger::secret_chat::GetMyChatsResponse* resp
    ) -> grpc::Status override;

    auto DisconnectFromChat(
        grpc::ServerContext* context,
        const messenger::secret_chat::DisconnectFromChatRequest* req,
        messenger::secret_chat::DisconnectFromChatResponse* resp
    ) -> grpc::Status override;

private:
    ports::driven::ISessionTokenService& token_service_;
    ports::driving::ICreateChat& create_chat_uc_;
    ports::driving::IConnectToChat& connect_to_chat_uc_;
    ports::driving::ICloseChat& close_chat_uc_;
    ports::driving::IGetMyChats& get_my_chats_uc_;
    ports::driving::IDisconnectFromChat& disconnect_from_chat_uc_;
};

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_SECRET_CHAT_GRPC_HANDLER_HPP
