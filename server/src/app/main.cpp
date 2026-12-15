#include "adapters/driven/events/in_memory_event_bus.hpp"
#include "adapters/driven/rabbitmq/rabbitmq_message_broker.hpp"
#include "adapters/driven/postgres/pg_connection_pool.hpp"
#include "adapters/driven/postgres/pg_user_repository.hpp"
#include "adapters/driven/postgres/pg_friendship_repository.hpp"
#include "adapters/driven/spdlog/spdlog_logger.hpp"
#include "adapters/driven/security/jwt_token_service.hpp"
#include "adapters/driven/security/sodium_password_hasher.hpp"
#include "adapters/driving/grpc/auth_grpc_handler.hpp"
#include "adapters/driving/grpc/event_stream_grpc_handler.hpp"
#include "adapters/driving/grpc/friendship_grpc_handler.hpp"
#include "adapters/driven/postgres/pg_secret_chat_repository.hpp"
#include "adapters/driven/registry/in_memory_chat_connection_registry.hpp"
#include "adapters/driving/grpc/secret_chat_grpc_handler.hpp"
#include "adapters/driving/grpc/messaging_grpc_handler.hpp"

#include "core/application/auth/register_user_use_case.hpp"
#include "core/application/auth/login_user_use_case.hpp"
#include "core/application/friendship/send_request_use_case.hpp"
#include "core/application/friendship/accept_request_use_case.hpp"
#include "core/application/friendship/decline_request_use_case.hpp"
#include "core/application/friendship/remove_friend_use_case.hpp"
#include "core/application/friendship/get_friends_use_case.hpp"
#include "core/application/friendship/get_pending_requests_use_case.hpp"
#include "core/application/friendship/unblock_friend_use_case.hpp"
#include "core/application/messaging/send_fragment_use_case.hpp"
#include "core/application/messaging/cancel_transfer_use_case.hpp"
#include "core/application/secret_chat/close_chat_use_case.hpp"
#include "core/application/secret_chat/connect_to_chat_use_case.hpp"
#include "core/application/secret_chat/create_chat_use_case.hpp"
#include "core/application/secret_chat/disconnect_from_chat_use_case.hpp"
#include "core/application/secret_chat/get_my_chats_use_case.hpp"

#include <grpcpp/grpcpp.h>
#include "config.hpp"

#include <print>
#include <cstdlib>
#include <memory>
#include <mutex>

int main(int argc, char** argv)
try
{
    using namespace server;
    const auto config { app::load_config(argc, argv) };
    adapters::driven::SpdlogLogger logger(config.log_path, true);

    try
    {
        adapters::driven::PgConnectionPool pg_pool(config.postgres_connection, config.postgres_pool_size);

        adapters::driven::PgUserRepository user_repo(logger, pg_pool);
        adapters::driven::PgFriendshipRepository friendship_repo(pg_pool, logger);

        adapters::driven::SodiumPasswordHasher hasher;
        adapters::driven::JwtTokenService token_service(config.jwt_secret, config.jwt_ttl);

        app::RegisterUserUseCase register_uc(user_repo, hasher, logger);
        app::LoginUserUseCase login_uc(user_repo, hasher, logger, token_service);

        app::SendFriendshipRequestUseCase send_friend_req_uc(friendship_repo, user_repo, logger);
        app::AcceptFriendshipRequestUseCase accept_friend_req_uc(friendship_repo, logger);
        app::DeclineFriendshipRequestUseCase decline_friend_req_uc(friendship_repo, logger);
        app::RemoveFriendUseCase remove_friend_uc(friendship_repo, user_repo, logger);
        app::UnblockFriendUseCase unblock_friend_uc(friendship_repo, user_repo, logger);
        app::GetFriendsUseCase get_friends_uc(friendship_repo, logger);
        app::GetPendingRequestsUseCase get_pending_uc(friendship_repo, logger);

        adapters::driving::AuthGrpcHandler auth_handler(register_uc, login_uc);
        adapters::driving::FriendshipGrpcHandler friendship_handler(
            token_service,
            get_friends_uc,
            remove_friend_uc,
            unblock_friend_uc,
            send_friend_req_uc,
            accept_friend_req_uc,
            decline_friend_req_uc,
            get_pending_uc
        );
        adapters::driven::InMemoryEventBus event_publisher;
        adapters::driven::RabbitMqMessageBroker message_broker { config.rabbitmq, logger };
        ports::driven::InMemoryChatConnectionRegistry connections;
        adapters::driving::EventStreamGrpcHandler event_stream_handler(
            token_service,
            event_publisher,
            message_broker,
            connections,
            config.event_poll_interval
        );

        adapters::driven::PgSecretChatRepository secret_chat_repo(logger, pg_pool);
        std::mutex chat_delivery_mutex;
        app::SendFragmentUseCase send_fragment_uc(secret_chat_repo, message_broker, connections, chat_delivery_mutex);
        app::CancelTransferUseCase cancel_transfer_uc(secret_chat_repo, message_broker);
        adapters::driving::MessagingGrpcHandler messaging_handler(
            token_service,
            send_fragment_uc,
            message_broker,
            cancel_transfer_uc
        );

        app::CreateChatUseCase create_chat_uc(friendship_repo, secret_chat_repo, logger);
        app::ConnectToChatUseCase connect_to_chat_uc(secret_chat_repo, connections, event_publisher, logger);
        app::CloseChatUseCase close_chat_uc(secret_chat_repo, connections, event_publisher, logger);
        app::GetMyChatsUseCase get_my_chats_uc(secret_chat_repo, logger);
        app::DisconnectFromChatUseCase disconnect_from_chat_uc(connections, logger, message_broker, chat_delivery_mutex);

        adapters::driving::SecretChatGrpcHandler secret_chat_handler(
            token_service,
            create_chat_uc,
            connect_to_chat_uc,
            close_chat_uc,
            get_my_chats_uc,
            disconnect_from_chat_uc
        );

        const auto& address { config.listen_address };
        grpc::ServerBuilder builder;
        builder.AddListeningPort(address, grpc::InsecureServerCredentials());
        builder.RegisterService(&auth_handler);
        builder.RegisterService(&friendship_handler);
        builder.RegisterService(&secret_chat_handler);
        builder.RegisterService(&event_stream_handler);
        builder.RegisterService(&messaging_handler);

        std::unique_ptr<grpc::Server> grpc_server(builder.BuildAndStart());
        if (!grpc_server)
        {
            logger.error("Failed to start gRPC server on {}", address);
            return EXIT_FAILURE;
        }

        logger.info("Server listening on {}", address);
        grpc_server->Wait();
    }
    catch (const std::exception& ex)
    {
        logger.error("Fatal error in main: {}", ex.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
catch (const std::exception& error)
{
    std::println(stderr, "Server startup failed: {}", error.what());
    return EXIT_FAILURE;
}
