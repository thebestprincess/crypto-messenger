#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP

#include "core/ports/driving/auth_service.hpp"
#include "auth.grpc.pb.h"

#include <grpcpp/channel.h>

#include <memory>

namespace client::adapters::driven
{

class AuthGrpcClient final
    : public ports::driving::IRegisterUser
    , public ports::driving::ILoginUser
{
public:
    explicit AuthGrpcClient(const std::shared_ptr<grpc::Channel>& channel);

    [[nodiscard]] auto execute(const ports::RegisterCommand& command)
        -> ports::ServerResult<shd::UserId> override;

    [[nodiscard]] auto execute(const ports::LoginCommand& command)
        -> ports::ServerResult<shd::SessionToken> override;

private:
    std::unique_ptr<messenger::auth::AuthService::Stub> stub_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_AUTH_GRPC_CLIENT_HPP
