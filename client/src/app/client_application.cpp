#include "adapters/driven/grpc/auth_grpc_client.hpp"
#include "adapters/driven/grpc/event_stream_grpc_client.hpp"
#include "adapters/driven/grpc/friendship_grpc_client.hpp"
#include "adapters/driven/grpc/chat_service_grpc_client.hpp"
#include "adapters/driven/grpc/messaging_grpc_client.hpp"
#include "client_application.hpp"
#include "core/application/auth/login_user_use_case.hpp"
#include "core/application/auth/register_user_use_case.hpp"
#include "core/application/chat/disconnect_from_chat_use_case.hpp"
#include "core/application/friendship/accept_request_use_case.hpp"
#include "core/application/friendship/decline_request_use_case.hpp"
#include "core/application/friendship/get_friends_use_case.hpp"
#include "core/application/friendship/get_pending_requests_use_case.hpp"
#include "core/application/friendship/remove_friend_use_case.hpp"
#include "core/application/friendship/send_request_use_case.hpp"
#include "core/application/friendship/unblock_friend_use_case.hpp"

#include "chat_profile.hpp"

#include <grpcpp/create_channel.h>
#include <grpcpp/security/credentials.h>

namespace client::app
{

auto run_client(
    const Config& config,
    const RunClientUi& run_ui
)
    -> int
{
    namespace driven = client::adapters::driven;

    const auto channel {
        grpc::CreateChannel(config.server_address, grpc::InsecureChannelCredentials())
    };

    driven::AuthGrpcClient auth { channel, config.rpc_timeout };
    driven::SecretChatGrpcClient secret_chat { channel, config.rpc_timeout };
    driven::EventStreamGrpcClient events { channel, config.stream_ready_timeout, config.stream_reconnect_delay };
    driven::MessagingGrpcClient messaging { channel, config.rpc_timeout };

    driven::FriendshipGrpcClient friendship { channel, config.rpc_timeout };

    app::RegisterUserUseCase register_user { auth };
    app::LoginUserUseCase login_user { auth };
    app::SendFriendshipRequestUseCase send_request { friendship };
    app::AcceptFriendshipRequestUseCase accept_request { friendship };
    app::DeclineFriendshipRequestUseCase decline_request { friendship };
    app::RemoveFriendUseCase remove_friend { friendship };
    app::UnblockFriendUseCase unblock_friend { friendship };
    app::GetFriendsUseCase get_friends { friendship };
    app::GetPendingRequestsUseCase get_pending_requests { friendship };
    app::DisconnectFromChatUseCase disconnect_from_chat { secret_chat };

    const app::ChatProfilePorts chat_ports {
        .create_chat = secret_chat,
        .connect_to_chat = secret_chat,
        .close_chat = secret_chat,
        .get_my_chats = secret_chat,
        .subscribe_events = events,
        .send_fragment = messaging,
        .ack_fragment = messaging,
        .transfers = messaging
    };
    return run_ui({
        .register_user = register_user,
        .login_user = login_user,
        .send_request = send_request,
        .accept_request = accept_request,
        .decline_request = decline_request,
        .remove_friend = remove_friend,
        .unblock_friend = unblock_friend,
        .get_friends = get_friends,
        .get_pending_requests = get_pending_requests,
        .disconnect_from_chat = disconnect_from_chat,
        .open_chat_session = [&chat_ports, &config](std::string_view login)
        {
            return app::open_chat_session(chat_ports, config, login);
        }
    });
}

} // namespace client::app
