#ifndef SERVER_PORTS_DRIVEN_TOKEN_SERVICE_HPP
#define SERVER_PORTS_DRIVEN_TOKEN_SERVICE_HPP

#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <string>
#include <string_view>

namespace server::ports::driven
{

class ISessionTokenService
{
public:
    virtual ~ISessionTokenService() = default;

    [[nodiscard]] virtual auto issue_token(shd::UserId user_id)
        -> std::expected<std::string, domain::AuthError> = 0;

    [[nodiscard]] virtual auto verify_token(std::string_view token) const
        -> std::expected<shd::UserId, domain::AuthError> = 0;
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_TOKEN_SERVICE_HPP
