#include "register_user_use_case.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/domain/user/user.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driving/auth_service.hpp"

namespace server::app
{

RegisterUserUseCase::RegisterUserUseCase(
    ports::driven::IUserRepository& user_repo,
    ports::driven::IPasswordHasher& hasher,
    ports::driven::ILogger& logger
)
    : user_repo_(user_repo)
    , hasher_(hasher)
    , logger_(logger)
{}

auto RegisterUserUseCase::execute(
    const ports::driving::RegisterCommand& cmd
) noexcept
    -> std::expected<ports::driving::RegisterResult, domain::AuthError>
{
    const auto expected_login { domain::Login::create(cmd.login) };
    if (!expected_login)
    {
        return std::unexpected(domain::AuthError::InvalidLoginFormat);
    }

    const auto expected_existing { user_repo_.find_by_login(*expected_login) };
    if (!expected_existing)
    {
        return std::unexpected(domain::AuthError::InternalError);
    }
    if (*expected_existing)
    {
        return std::unexpected(domain::AuthError::LoginAlreadyTaken);
    }

    const auto expected_hash { hasher_.hash(cmd.password) };
    if (!expected_hash)
    {
        return std::unexpected(domain::AuthError::InvalidPasswordFormat);
    }

    const auto expected_user_id { user_repo_.next_id() };
    if (!expected_user_id)
    {
        return std::unexpected(domain::AuthError::UnableToGenerateUserId);
    }
    const auto user_id = *expected_user_id;
    auto user { domain::User::create(user_id, *expected_login, *expected_hash) };

    const auto expected_save_result { user_repo_.save(user) };
    if (!expected_save_result)
    {
        return std::unexpected(domain::AuthError::InternalError);
    }

    const auto result { user.activate(domain::Role::User) };
    (void)result;

    logger_.info("Registered new user with id={}", user_id);
    return ports::driving::RegisterResult{ user_id };
}

} // namespace server::app
