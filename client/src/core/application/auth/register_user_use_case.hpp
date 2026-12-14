#ifndef CLIENT_APP_AUTH_REGISTER_USER_USE_CASE_HPP
#define CLIENT_APP_AUTH_REGISTER_USER_USE_CASE_HPP

#include "core/ports/driving/auth_service.hpp"

namespace client::ports::driven
{
class IRegisterUser;
}

namespace client::app
{

class RegisterUserUseCase final : public ports::driving::IRegisterUser
{
public:
    explicit RegisterUserUseCase(ports::driven::IRegisterUser& service);

    [[nodiscard]] auto execute(const ports::RegisterCommand& command)
        -> ports::ServerResult<shd::UserId> override;

private:
    ports::driven::IRegisterUser& service_;
};

} // namespace client::app

#endif // CLIENT_APP_AUTH_REGISTER_USER_USE_CASE_HPP
