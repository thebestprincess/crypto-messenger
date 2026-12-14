#ifndef CLIENT_CORE_PORTS_DRIVEN_AUTH_SERVICE_HPP
#define CLIENT_CORE_PORTS_DRIVEN_AUTH_SERVICE_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

namespace client::ports::driven
{

class IRegisterUser
{
public:
    virtual ~IRegisterUser() = default;

    [[nodiscard]] virtual auto register_user(const RegisterCommand& command)
        -> ServerResult<shd::UserId> = 0;
};

class ILoginUser
{
public:
    virtual ~ILoginUser() = default;

    [[nodiscard]] virtual auto login_user(const LoginCommand& command)
        -> ServerResult<shd::SessionToken> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_CORE_PORTS_DRIVEN_AUTH_SERVICE_HPP
