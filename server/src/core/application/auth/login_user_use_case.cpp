#include "login_user_use_case.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/domain/user/user.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driving/auth_service.hpp"
#include <expected>

namespace server::app
{
LoginUserUseCase::LoginUserUseCase(
    ports::driven::IUserRepository& user_repo,
    ports::driven::IPasswordHasher& hasher,
    ports::driven::ILogger& logger
)
    : user_repo_(user_repo)
    , hasher_(hasher)
    , logger_(logger)
{}

auto LoginUserUseCase::execute(
    const ports::driving::LoginCommand& cmd
) noexcept
    -> std::expected<ports::driving::LoginResult, domain::AuthError>
{
    const auto expected_login { domain::Login::create(cmd.login) };
    if (!expected_login)
    {
        return std::unexpected(domain::AuthError::InvalidLoginFormat);
    }

    const auto expected_user { user_repo_.find_by_login(*expected_login) };
    if (!expected_user)
    {
        return std::unexpected(domain::AuthError::InternalError);
    }
    const domain::User& user = expected_user->value();

    if (user.status() == domain::User::Status::Blocked)
    {
        return std::unexpected(domain::AuthError::BlockedUser);
    }

    const auto expected_success { hasher_.verify(cmd.password, user.password_hash()) };
    if (!expected_success)
    {
        return std::unexpected(domain::AuthError::InternalError);
    }
    const bool success { *expected_success };
    if (!success)
    {
        return std::unexpected(domain::AuthError::InvalidLoginOrPassword);
    }

    logger_.info("User has logged in with id={}", user.id());
    return ports::driving::LoginResult{ "1234" };
}

} // namespace server::app
