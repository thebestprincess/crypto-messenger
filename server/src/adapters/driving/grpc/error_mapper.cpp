#include "adapters/driving/grpc/error_mapper.hpp"
#include "core/domain/shared/errors.hpp"

#include <utility>

namespace server::adapters::driving
{

using grpc::Status;
using grpc::StatusCode;

auto to_grpc_status(
    const domain::AuthError& err
)
    -> Status
{
    using enum domain::AuthError;

    switch (err)
    {
        case InvalidLoginFormat:
            return Status(StatusCode::INVALID_ARGUMENT, "Invalid login format");
        case InternalError:
        case TokenGenerationFailure:
        case UnableToActivateUser:
        case UnableToGenerateUserId:
            return Status(StatusCode::INTERNAL, "Internal server error");
        case LoginAlreadyTaken:
            return Status(StatusCode::ALREADY_EXISTS, "Login is already taken");
        case LoginDoesntExist:
        case InvalidLoginOrPassword:
        case UserDoesntExist:
            return Status(StatusCode::UNAUTHENTICATED, "Invalid login or password");
        case InvalidPasswordFormat:
            return Status(StatusCode::INVALID_ARGUMENT, "Password does not meet requirements");
        case BlockedUser:
            return Status(StatusCode::FAILED_PRECONDITION, "The user has been blocked");
        case InvalidOrExpiredToken:
            return Status(StatusCode::UNAUTHENTICATED, "Invalid or expired session token");
    }
    std::unreachable();
}

auto to_grpc_status(
    const domain::FriendError& err
)
    -> Status
{
    using enum domain::FriendError;

    switch(err)
    {
        case InternalError:
            return Status(StatusCode::INTERNAL, "Internal server error");
        case AlreadyExists:
            return Status(StatusCode::ALREADY_EXISTS, "Friendship already exists");
        case NotFound:
            return Status(StatusCode::NOT_FOUND, "Friendship doesn't found");
        case UserBlocked:
            return Status(StatusCode::FAILED_PRECONDITION, "The user has been blocked");
        case FriendshipInvariantViolation:
            return Status(StatusCode::INVALID_ARGUMENT, "Invalid friendship request");
    }
}

// Status to_grpc_status(const domain::ChatError& err)
// {
//     using enum domain::ChatError;
//
//     switch (err) {
//         case ChatNotFound:
//             return Status(StatusCode::NOT_FOUND, "Secret chat not found");
//         case NotAChatMember:
//             return Status(StatusCode::PERMISSION_DENIED, "You are not a member of this chat");
//         case ChatClosed:
//             return Status(StatusCode::FAILED_PRECONDITION, "Secret chat is already closed");
//         case ChatNotActive:
//             return Status(StatusCode::FAILED_PRECONDITION, "Secret chat is not active yet");
//         case InvalidKeyLength:
//             return Status(StatusCode::INVALID_ARGUMENT, "Invalid DH public key length");
//         case RateLimitExceeded:
//             return Status(StatusCode::RESOURCE_EXHAUSTED, "Too many chats created, try again later");
//         case InternalError:
//             return Status(StatusCode::INTERNAL, "Internal server error");
//     }
//     std::unreachable();
// }

// TODO to_grpc_status for FriendshipError and MessageError...

} // namespace server::adapters::driving
