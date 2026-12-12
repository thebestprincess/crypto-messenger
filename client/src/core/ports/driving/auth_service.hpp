#ifndef CLIENT_CORE_PORTS_DRIVING_AUTH_SERVICE_HPP
#define CLIENT_CORE_PORTS_DRIVING_AUTH_SERVICE_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

namespace client::ports::driving
{

class IRegisterUser
{
public:
    virtual ~IRegisterUser() = default;

    [[nodiscard]] virtual auto execute(const RegisterCommand& command)
        -> ServerResult<shd::UserId> = 0;
};

class ILoginUser
{
public:
    virtual ~ILoginUser() = default;

    [[nodiscard]] virtual auto execute(const LoginCommand& command)
        -> ServerResult<shd::SessionToken> = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_CORE_PORTS_DRIVING_AUTH_SERVICE_HPP
