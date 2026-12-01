#ifndef SERVER_PORTS_DRIVING_AUTH_SERVICE_HPP
#define SERVER_PORTS_DRIVING_AUTH_SERVICE_HPP

#include "shared/ids.hpp"
#include "core/domain/shared/errors.hpp"

#include <expected>
#include <string>

namespace server::ports::driving
{

struct RegisterCommand
{
    std::string login;
    std::string password;
};

struct RegisterResult
{
    shd::UserId user_id;
};

class IRegisterUser
{
public:
    virtual ~IRegisterUser() = default;
    virtual auto execute(const RegisterCommand& cmd) noexcept
        -> std::expected<RegisterResult, domain::AuthError> = 0;
};

struct LoginCommand
{
    std::string login;
    std::string password;
};

struct LoginResult
{
    std::string session_token;
};

class ILoginUser
{
public:
    virtual ~ILoginUser() = default;
    virtual auto execute(const LoginCommand& cmd) noexcept
        -> std::expected<LoginResult, domain::AuthError> = 0;
};

} // namespace server::ports::driving

#endif // SERVER_PORTS_DRIVING_AUTH_SERVICE_HPP
