#ifndef SERVER_DOMAIN_ERROR_HPP
#define SERVER_DOMAIN_ERROR_HPP

#include <cstdint>

namespace server::domain
{

enum class AuthError : std::uint8_t
{
    InvalidLoginFormat,
    InternalError,
    LoginAlreadyTaken,
    LoginDoesntExist,
    InvalidPasswordFormat,
    UnableToGenerateUserId,
    InvalidLoginOrPassword,
    BlockedUser,
    TokenGenerationFailure,
    InvalidOrExpiredToken,
    UnableToActivateUser,
    UserDoesntExist,
};

enum class RepoError : std::uint8_t
{
    UnableToGetNextUserId,
    ConnectionPoolFailure,
    CorruptedData,
    DatabaseUnavailable,
    SaveFailure,
    RemoveFailure,
    AlreadyExists,
};

enum class FriendError : std::uint8_t
{
    InternalError,
    AlreadyExists,
    NotFound,
    UserBlocked,
    FriendshipInvariantViolation,
};

enum class ChatError : std::uint8_t
{

};

enum class MessageError : std::uint8_t
{

};

} // namespace server::domain

#endif // SERVER_DOMAIN_ERROR_HPP
