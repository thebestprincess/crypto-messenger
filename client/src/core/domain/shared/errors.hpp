#ifndef CLIENT_DOMAIN_SHARED_ERRORS_HPP
#define CLIENT_DOMAIN_SHARED_ERRORS_HPP

#include <optional>
#include <string>

namespace client::domain
{

enum class ServerErrorKind
{
    InvalidRequest,
    InvalidResponse,
    RemoteFailure,
    StreamNotReady,
    LocalStorage,
    ChatClosed,
    KeyExchange,
    QueueFull,
    TransferCancelled,
};

struct ServerError
{
    ServerErrorKind kind;
    std::string message;
    std::optional<int> remote_status {};
};

} // namespace client::domain

#endif // CLIENT_DOMAIN_SHARED_ERRORS_HPP
