#ifndef SERVER_APP_AUTH_REGISTER_USER_USE_CASE_HPP
#define SERVER_APP_AUTH_REGISTER_USER_USE_CASE_HPP

#include "core/ports/driving/auth_service.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driven/password_hasher.hpp"
#include "core/ports/driven/logger.hpp"

#include <expected>

namespace server::app
{

class RegisterUserUseCase final : public ports::driving::IRegisterUser
{
public:
    RegisterUserUseCase(
        ports::driven::IUserRepository& user_repo,
        ports::driven::IPasswordHasher& hasher,
        ports::driven::ILogger& logger
    );

    auto execute(const ports::driving::RegisterCommand& cmd) noexcept
        -> std::expected<ports::driving::RegisterResult, domain::AuthError> override;

private:
    ports::driven::IUserRepository& user_repo_;
    ports::driven::IPasswordHasher& hasher_;
    ports::driven::ILogger& logger_;
};

} // namespace server::app

#endif // SERVER_APP_AUTH_REGISTER_USER_USE_CASE_HPP
