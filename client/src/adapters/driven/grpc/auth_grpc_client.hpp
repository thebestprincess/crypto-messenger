#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP

#include "core/ports/driven/auth_service.hpp"
#include "auth.grpc.pb.h"

#include <grpcpp/channel.h>

#include <chrono>
#include <memory>

namespace client::adapters::driven
{

class AuthGrpcClient final
    : public ports::driven::IRegisterUser
    , public ports::driven::ILoginUser
{
public:
    explicit AuthGrpcClient(const std::shared_ptr<grpc::Channel>& channel, std::chrono::milliseconds timeout);

    [[nodiscard]] auto register_user(const ports::RegisterCommand& command)
        -> ports::ServerResult<shd::UserId> override;

    [[nodiscard]] auto login_user(const ports::LoginCommand& command)
        -> ports::ServerResult<shd::SessionToken> override;

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<messenger::auth::AuthService::Stub> stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP
