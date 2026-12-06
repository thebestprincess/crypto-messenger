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
    ports::driven::ILogger& logger,
    ports::driven::ISessionTokenService& token_generator
)
    : user_repo_(user_repo)
    , hasher_(hasher)
    , logger_(logger)
    , token_gen_(token_generator)
{}

auto LoginUserUseCase::execute(
    const ports::driving::LoginCommand& cmd
)
    -> std::expected<ports::driving::LoginResult, domain::AuthError>
{
    const auto login_res { domain::Login::create(cmd.login) };
    if (!login_res)
    {
        return std::unexpected(domain::AuthError::InvalidLoginFormat);
    }

    auto find_res { user_repo_.find_by_login(*login_res) };
    if (!find_res)
    {
        logger_.error("Find by login returned unexpected");
        return std::unexpected(domain::AuthError::InternalError);
    }

    auto& user_opt { *find_res };
    if (!user_opt)
    {
        return std::unexpected(domain::AuthError::UserDoesntExist);
    }

    domain::User& user { *user_opt };
    if (user.status() == domain::User::Status::Blocked)
    {
        return std::unexpected(domain::AuthError::BlockedUser);
    }

    const auto verified_res { hasher_.verify(cmd.password, user.password_hash()) };
    if (!verified_res)
    {
        logger_.error("Veify returned unexpected");
        return std::unexpected(domain::AuthError::InternalError);
    }
    const bool success { *verified_res };
    if (!success)
    {
        return std::unexpected(domain::AuthError::InvalidLoginOrPassword);
    }

    const auto result { user.activate(domain::Role::User) };
    if (!result.has_value())
    {
        logger_.error("Activate returned unexpected");
        return std::unexpected(domain::AuthError::UnableToActivateUser);
    }
    if (!user_repo_.save(user))
    {
        logger_.error("Save returned unexpected");
        return std::unexpected(domain::AuthError::InternalError);
    }

    const auto token_res { token_gen_.issue_token(user.id().value()) };
    if (!token_res)
    {
        logger_.error("issue_token returned unexpected");
        return std::unexpected(token_res.error());
    }

    logger_.info("User has logged in with id={} and obtained a token.", *user.id());
    return ports::driving::LoginResult{ *token_res };
}

} // namespace server::app
