#include "register_user_use_case.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/domain/user/user.hpp"
#include "core/ports/driven/password_hasher.hpp"
#include "core/ports/driven/user_repository.hpp"
#include "core/ports/driving/auth_service.hpp"
#include <expected>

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
)
    -> std::expected<ports::driving::RegisterResult, domain::AuthError>
{
    const auto login_res { domain::Login::create(cmd.login) };
    if (!login_res)
    {
        return std::unexpected(domain::AuthError::InvalidLoginFormat);
    }

    const auto find_res { user_repo_.find_by_login(*login_res) };
    if (!find_res)
    {
        return std::unexpected(domain::AuthError::InternalError);
    }
    if (*find_res)
    {
        return std::unexpected(domain::AuthError::LoginAlreadyTaken);
    }

    const auto hash_res { hasher_.hash(cmd.password) };
    if (!hash_res)
    {
        if (hash_res.error() == ports::driven::PasswordHasherError::MemoryAllocationFailure)
        {
            return std::unexpected(domain::AuthError::InternalError);
        }

        return std::unexpected(domain::AuthError::InvalidPasswordFormat);
    }

    auto user { domain::User::create(*login_res, *hash_res) };

    const auto saved_user_id_res { user_repo_.save(user) };
    if (!saved_user_id_res)
    {
        switch (saved_user_id_res.error())
        {
        case domain::RepoError::AlreadyExists:
            return std::unexpected(domain::AuthError::LoginAlreadyTaken);
        case domain::RepoError::CorruptedData:
            return std::unexpected(domain::AuthError::InvalidLoginOrPassword);
        default:
            return std::unexpected(domain::AuthError::InternalError);
        }
    }

    logger_.info("Registered new user with id={}", *saved_user_id_res);
    return ports::driving::RegisterResult{ *saved_user_id_res };
}

} // namespace server::app
