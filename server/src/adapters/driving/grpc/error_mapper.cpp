#include "adapters/driving/grpc/error_mapper.hpp"
#include "core/domain/shared/errors.hpp"

#include <utility>

namespace server::adapters::driving
{
auto to_grpc_status(const domain::AuthError& err)
    -> grpc::Status
{
    using grpc::StatusCode;
    using enum domain::AuthError;
    switch (err)
    {
        case InvalidLoginFormat:
            return { StatusCode::INVALID_ARGUMENT, "Invalid login format" };
        case InternalError:
        case TokenGenerationFailure:
        case UnableToActivateUser:
        case UnableToGenerateUserId:
            return { StatusCode::INTERNAL, "Internal server error" };
        case LoginAlreadyTaken:
            return { StatusCode::ALREADY_EXISTS, "Login is already taken" };
        case LoginDoesntExist:
        case InvalidLoginOrPassword:
        case UserDoesntExist:
            return { StatusCode::UNAUTHENTICATED, "Invalid login or password" };
        case InvalidPasswordFormat:
            return { StatusCode::INVALID_ARGUMENT, "Password does not meet requirements" };
        case BlockedUser:
            return { StatusCode::FAILED_PRECONDITION, "The user has been blocked" };
        case InvalidOrExpiredToken:
            return { StatusCode::UNAUTHENTICATED, "Invalid or expired session token" };
    }
    std::unreachable();
}

auto to_grpc_status(const domain::FriendError& err)
    -> grpc::Status
{
    using grpc::StatusCode;
    using enum domain::FriendError;
    switch(err)
    {
        case InternalError:
            return { StatusCode::INTERNAL, "Internal server error" };
        case AlreadyExists:
            return { StatusCode::ALREADY_EXISTS, "Friendship already exists" };
        case NotFound:
            return { StatusCode::NOT_FOUND, "Friendship doesn't found" };
        case UserBlocked:
            return { StatusCode::FAILED_PRECONDITION, "The user has been blocked" };
        case FriendshipInvariantViolation:
            return { StatusCode::INVALID_ARGUMENT, "Invalid friendship request" };
    }
    std::unreachable();
}

auto to_grpc_status(const domain::ChatError& error)
    -> grpc::Status
{
    using grpc::StatusCode;
    using enum domain::ChatError;
    switch (error)
    {
    case InvalidName:
        return { StatusCode::INVALID_ARGUMENT, "Invalid chat name" };
    case SelfChatNotAllowed:
        return { StatusCode::INVALID_ARGUMENT, "Cannot create a chat with yourself" };
    case InvalidConfig:
        return { StatusCode::INVALID_ARGUMENT, "Invalid chat configuration" };
    case InvalidDhPublicKey:
        return { StatusCode::INVALID_ARGUMENT, "Invalid DH public key" };
    case ChatNotFound:
        return { StatusCode::NOT_FOUND, "Secret chat not found" };
    case NotAChatMember:
        return { StatusCode::PERMISSION_DENIED, "You are not a chat member" };
    case PeerIsNotAnAcceptedContact:
        return { StatusCode::FAILED_PRECONDITION, "Peer is not an accepted contact" };
    case InvalidChatState:
        return { StatusCode::FAILED_PRECONDITION, "Invalid secret chat state" };
    case PublicKeyAlreadySubmitted:
        return { StatusCode::ALREADY_EXISTS, "Public key already submitted" };
    case ConcurrentModification:
        return { StatusCode::ABORTED, "Secret chat was modified concurrently" };
    case InternalError:
        break;
    }

    return { StatusCode::INTERNAL, "Internal server error" };
}

} // namespace server::adapters::driving
