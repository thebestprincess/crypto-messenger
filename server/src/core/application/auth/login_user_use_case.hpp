#ifndef SERVER_APP_AUTH_LOGIN_USER_USE_CASE_HPP
#define SERVER_APP_AUTH_LOGIN_USER_USE_CASE_HPP

#include "core/ports/driven/token_service.hpp"
#include "core/ports/driving/auth_service.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driven/password_hasher.hpp"
#include "core/ports/driven/logger.hpp"

#include <expected>

namespace server::app
{

class LoginUserUseCase  final : public ports::driving::ILoginUser
{
public:
    LoginUserUseCase(
        ports::driven::IUserRepository& user_repo,
        ports::driven::IPasswordHasher& hasher,
        ports::driven::ILogger& logger,
        ports::driven::ISessionTokenService& token_generator
    );

    auto execute(const ports::driving::LoginCommand& cmd) noexcept
        -> std::expected<ports::driving::LoginResult, domain::AuthError> override;

private:
    ports::driven::IUserRepository& user_repo_;
    ports::driven::IPasswordHasher& hasher_;
    ports::driven::ILogger& logger_;
    ports::driven::ISessionTokenService& token_gen_;
};

} // namespace server::app

#endif // SERVER_APP_AUTH_LOGIN_USER_USE_CASE_HPP
