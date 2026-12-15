#ifndef CLIENT_ADAPTERS_DRIVEN_GRPC_GRPC_REQUEST_HPP
#define CLIENT_ADAPTERS_DRIVEN_GRPC_GRPC_REQUEST_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <grpcpp/client_context.h>
#include <grpcpp/support/status.h>

#include <chrono>
#include <cstdint>
#include <stop_token>
#include <utility>

namespace client::adapters::driven::detail
{

using domain::ServerError;
using domain::ServerErrorKind;
using ports::ServerResult;

inline void attach_token(grpc::ClientContext& context, const shd::SessionToken& token)
{
    context.AddMetadata("authorization", "Bearer " + token.expose());
}

[[nodiscard]] inline auto to_server_error(const grpc::Status& status)
    -> ServerError
{
    return {
        ServerErrorKind::RemoteFailure,
        status.error_message(),
        static_cast<int>(status.error_code())
    };
}

template <
    typename Stub,
    typename Request,
    typename Response
>
auto call(
    std::chrono::milliseconds timeout,
    Stub& stub,
    grpc::Status (Stub::*rpc)(grpc::ClientContext*, const Request&, Response*),
    const Request& request,
    const shd::SessionToken* token = nullptr,
    std::stop_token stop = {}
)
    -> ServerResult<Response>
{
    grpc::ClientContext context;
    context.set_deadline(std::chrono::system_clock::now() + timeout);
    if (token)
    {
        attach_token(context, *token);
    }
    const std::stop_callback cancel { stop, [&context] { context.TryCancel(); } };

    Response response;
    const auto status { (stub.*rpc)(&context, request, &response) };
    if (!status.ok())
    {
        return std::unexpected(to_server_error(status));
    }
    return response;
}

auto completed(auto result)
    -> ServerResult<void>
{
    if (!result)
    {
        return std::unexpected(std::move(result.error()));
    }
    return {};
}

template <typename Id>
auto response_id(std::uint64_t value)
    -> ServerResult<Id>
{
    const auto id { Id::create(value) };
    if (!id)
    {
        return std::unexpected(ServerError{ ServerErrorKind::InvalidResponse, "Server returned an invalid ID" });
    }

    return *id;
}

} // namespace client::adapters::driven::detail

#endif // CLIENT_ADAPTERS_DRIVEN_GRPC_GRPC_REQUEST_HPP
