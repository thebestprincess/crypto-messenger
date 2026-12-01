#ifndef SERVER_ADAPTERS_DRIVING_AUTH_GRPC_HANDLER_HPP
#define SERVER_ADAPTERS_DRIVING_AUTH_GRPC_HANDLER_HPP

#include "auth.grpc.pb.h"
#include "auth.pb.h"
#include "core/ports/driving/auth_service.hpp"
#include <grpcpp/server_context.h>
#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

class AuthGrpcHandler final : public messenger::auth::AuthService::Service
{
public:
    AuthGrpcHandler(
        ports::driving::IRegisterUser& register_uc,
        ports::driving::ILoginUser& login_uc
    );

    auto Register(
        grpc::ServerContext* context,
        const messenger::auth::RegisterRequest* request,
        messenger::auth::RegisterResponse* response
    ) -> grpc::Status override;

    auto Login(
        grpc::ServerContext* context,
        const messenger::auth::LoginRequest* request,
        messenger::auth::LoginResponse* response
    ) -> grpc::Status override;

private:
    ports::driving::IRegisterUser& register_uc_;
    ports::driving::ILoginUser& login_uc_;
};

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_AUTH_GRPC_HANDLER_HPP
