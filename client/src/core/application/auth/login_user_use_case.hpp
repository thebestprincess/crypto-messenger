#ifndef CLIENT_APP_AUTH_LOGIN_USER_USE_CASE_HPP
#define CLIENT_APP_AUTH_LOGIN_USER_USE_CASE_HPP

#include "core/ports/driving/auth_service.hpp"

namespace client::ports::driven
{
class ILoginUser;
}

namespace client::app
{

class LoginUserUseCase final : public ports::driving::ILoginUser
{
public:
    explicit LoginUserUseCase(ports::driven::ILoginUser& service);

    [[nodiscard]] auto execute(const ports::LoginCommand& command)
        -> ports::ServerResult<shd::SessionToken> override;

private:
    ports::driven::ILoginUser& service_;
};

} // namespace client::app

#endif // CLIENT_APP_AUTH_LOGIN_USER_USE_CASE_HPP
