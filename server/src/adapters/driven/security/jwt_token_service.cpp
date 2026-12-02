#include "jwt_token_service.hpp"
#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <charconv>
#include <jwt-cpp/traits/nlohmann-json/defaults.h>

#include <expected>
#include <system_error>

namespace server::adapters::driven
{

JwtTokenService::JwtTokenService(
    std::string_view secret_key,
    std::chrono::seconds ttl
)
    : secret_key_(secret_key)
    , ttl_(ttl)
{}

auto JwtTokenService::issue_token(shd::UserId user_id)
    -> std::expected<std::string, domain::AuthError>
{
    try
    {
        const auto now { std::chrono::system_clock::now() };

        auto token {
            jwt::create()
                .set_type("JWT")
                .set_issuer("messenger-server")
                .set_subject(std::to_string(user_id.value()))
                .set_issued_at(now)
                .set_expires_at(now + ttl_)
                .sign(jwt::algorithm::hs256{ secret_key_ })
        };

        return token;
    }
    catch (const std::exception& ex)
    {
        return std::unexpected(domain::AuthError::TokenGenerationFailure);
    }
}

auto JwtTokenService::verify_token(std::string_view token) const
    -> std::expected<shd::UserId, domain::AuthError>
{
    try
    {
        const auto decoded { jwt::decode(std::string{ token }) };

        const auto verifier {
            jwt::verify()
                .allow_algorithm(jwt::algorithm::hs256{ secret_key_ })
                .with_issuer("messenger-server")
        };

        std::error_code ec{};
        verifier.verify(decoded, ec);
        if (ec)
        {
            return std::unexpected(domain::AuthError::InvalidOrExpiredToken);
        }

        if (!decoded.has_subject())
        {
            return std::unexpected(domain::AuthError::InvalidOrExpiredToken);
        }

        const auto subject { decoded.get_subject() };
        std::uint64_t raw_id{};
        const auto [ptr, conv_ec] {
            std::from_chars(subject.data(), subject.data() + subject.size(), raw_id)
        };
        if (conv_ec != std::errc{} || ptr != subject.data() + subject.size())
        {
            return std::unexpected(domain::AuthError::InvalidOrExpiredToken);
        }

        const auto user_id_res { shd::UserId::create(raw_id) };
        if (!user_id_res)
        {
            return std::unexpected(domain::AuthError::InvalidOrExpiredToken);
        }
        return *user_id_res;
    }
    catch (const std::exception& ex)
    {
        return std::unexpected(domain::AuthError::InvalidOrExpiredToken);
    }
}

} // namespace server::adapters::driven
