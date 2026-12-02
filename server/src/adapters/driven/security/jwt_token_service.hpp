#ifndef SERVER_ADAPTERS_DRIVEN_JWT_TOKEN_SERVICE_HPP
#define SERVER_ADAPTERS_DRIVEN_JWT_TOKEN_SERVICE_HPP

#include "core/ports/driven/token_service.hpp"
#include "core/domain/shared/errors.hpp"

#include <chrono>
#include <expected>
#include <string>

namespace server::adapters::driven
{

class JwtTokenService final : public ports::driven::ISessionTokenService
{
    std::string secret_key_;
    std::chrono::seconds ttl_;

public:
    JwtTokenService(
        std::string_view secret_key,
        std::chrono::seconds ttl
    );

    [[nodiscard]] virtual auto issue_token(shd::UserId user_id)
        -> std::expected<std::string, domain::AuthError> override;

    [[nodiscard]] virtual auto verify_token(std::string_view token) const
        -> std::expected<shd::UserId, domain::AuthError> override;
};

} // namespace server::adapters::driven


#endif // SERVER_ADAPTERS_DRIVEN_JWT_TOKEN_SERVICE_HPP
