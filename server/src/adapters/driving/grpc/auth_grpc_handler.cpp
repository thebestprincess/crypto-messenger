#include "auth_grpc_handler.hpp"
#include "adapters/driving/grpc/error_mapper.hpp"
#include "auth.pb.h"
#include "core/ports/driving/auth_service.hpp"
#include <grpcpp/support/status.h>

namespace server::adapters::driving
{
AuthGrpcHandler::AuthGrpcHandler(
    ports::driving::IRegisterUser& register_uc,
    ports::driving::ILoginUser& login_uc
)
    : register_uc_(register_uc)
    , login_uc_(login_uc)
{}

auto AuthGrpcHandler::Register(
    grpc::ServerContext* /* ctx */,
    const messenger::auth::RegisterRequest* request,
    messenger::auth::RegisterResponse* response
)
    -> grpc::Status
{
    ports::driving::RegisterCommand cmd { request->login(), request->password() };
    auto result { register_uc_.execute(cmd) };

    if (!result)
    {
        return to_grpc_status(result.error());
    }

    response->set_user_id(result->user_id.value());
    return grpc::Status::OK;
}

auto AuthGrpcHandler::Login(
    grpc::ServerContext* /* ctx */,
    const messenger::auth::LoginRequest* request,
    messenger::auth::LoginResponse* response
)
    -> grpc::Status
{
    ports::driving::LoginCommand cmd { request->login(), request->password() };
    auto result { login_uc_.execute(cmd) };

    if (!result)
    {
        return to_grpc_status(result.error());
    }

    response->set_session_token(result->session_token);
    return grpc::Status::OK;
}

} // namespace server::adapters::driving
