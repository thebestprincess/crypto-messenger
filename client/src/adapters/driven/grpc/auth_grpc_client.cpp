#include "auth_grpc_client.hpp"

#include "grpc_request.hpp"

namespace client::adapters::driven
{
namespace
{
namespace auth = ::messenger::auth;

using ports::ServerResult;
using detail::call;
using detail::response_id;
using domain::ServerError;
using domain::ServerErrorKind;

} // namespace

AuthGrpcClient::AuthGrpcClient(
    const std::shared_ptr<grpc::Channel>& channel,
    std::chrono::milliseconds timeout
)
    : timeout_(timeout)
    , stub_(auth::AuthService::NewStub(channel))
{}

auto AuthGrpcClient::register_user(const ports::RegisterCommand& command)
    -> ServerResult<shd::UserId>
{
    auth::RegisterRequest request;
    request.set_login(command.login);
    request.set_password(command.password);

    auto response { call(timeout_, *stub_, &auth::AuthService::Stub::Register, request) };
    return std::move(response).and_then([](const auth::RegisterResponse& result)
    {
        return response_id<shd::UserId>(result.user_id());
    });
}

auto AuthGrpcClient::login_user(const ports::LoginCommand& command)
    -> ServerResult<shd::SessionToken>
{
    auth::LoginRequest request;
    request.set_login(command.login);
    request.set_password(command.password);

    const auto response { call(timeout_, *stub_, &auth::AuthService::Stub::Login, request) };
    if (!response)
    {
        return std::unexpected(response.error());
    }
    if (response->session_token().empty())
    {
        return std::unexpected(ServerError{
            ServerErrorKind::InvalidResponse,
            "Server returned an empty session token"
        });
    }

    return shd::SessionToken{ response->session_token() };
}

} // namespace client::adapters::driven
