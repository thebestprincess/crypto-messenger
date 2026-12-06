#pragma once

#include "core/ports/driven/token_service.hpp"
#include "shared/ids.hpp"

#include <grpcpp/grpcpp.h>

#include <expected>
#include <string_view>

namespace server::adapters::driving
{

[[nodiscard]]
inline auto authenticate(
    const grpc::ServerContext* ctx,
    const ports::driven::ISessionTokenService& token_service
)
    -> std::expected<shd::UserId, grpc::Status>
{
    if (!ctx)
    {
        return std::unexpected(grpc::Status(grpc::StatusCode::INTERNAL, "Null server context"));
    }

    const auto& metadata { ctx->client_metadata() };
    const auto it { metadata.find("authorization") };
    if (it == metadata.end())
    {
        return std::unexpected(grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "Missing authorization header"));
    }

    std::string_view header(it->second.data(), it->second.length());

    constexpr std::string_view prefix { "Bearer " };
    if (!header.starts_with(prefix))
    {
        return std::unexpected(grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "Invalid auth scheme"));
    }

    const std::string_view token { header.substr(prefix.size()) };
    auto user_id_res { token_service.verify_token(token) };
    if (!user_id_res)
    {
        return std::unexpected(grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "Invalid or expired token"));
    }

    return *user_id_res;
}

} // namespace server::adapters::driving
