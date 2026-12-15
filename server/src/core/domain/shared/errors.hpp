#ifndef SERVER_DOMAIN_ERROR_HPP
#define SERVER_DOMAIN_ERROR_HPP

#include <cstdint>

namespace server::domain
{

/*
 * maybe:
 * enum class ErrorCategory
 * {
 *     NotFound
 *     Domain
 *     Repository
 *     Application
 * };
 *
 * struct AppError
 * {
 *     ErrorCategory cat;
 *     std::string_view code;       // program readable
 *     std::string_view description;
 * };
 */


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
    Conflict,
};

enum class RegistryError : std::uint8_t
{
    CorruptedData,
    RegistryUnavailable,
    AttachFailure,
    DetachFailure,
    AlreadyExists,
    Conflict,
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
    InvalidName,
    SelfChatNotAllowed,
    PeerIsNotAnAcceptedContact,
    InternalError,
    InvalidConfig,
    InvalidDhPublicKey,
    ChatNotFound,
    NotAChatMember,
    PublicKeyAlreadySubmitted,
    InvalidChatState,
    ConcurrentModification,
};

enum class MessageError : std::uint8_t
{
    TransferCancelled,
    TransferFinished,
    TransferNotFound,
    InvalidFragment,
    InvalidIv,
    ChatNotFound,
    NotAChatMember,
    ChatNotActive,
    SenderDisconnected,
    PeerDisconnected,
    BrokerFull,
    BrokerUnavailable,
    InternalError,
};

} // namespace server::domain

#endif // SERVER_DOMAIN_ERROR_HPP
