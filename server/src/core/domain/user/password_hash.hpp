#ifndef SERVER_DOMAIN_PASSWORD_HASHER_HPP
#define SERVER_DOMAIN_PASSWORD_HASHER_HPP

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace server::ports::driven
{
class IPasswordHasher;
} // namespace server::ports::driven

namespace server::domain
{
enum class PasswordHashError : std::uint8_t
{
    InvalidChar,
    Empty,
};

class PasswordHash
{
    std::string hash_;

    PasswordHash(std::string_view hash);

    friend ports::driven::IPasswordHasher;

public:
    [[nodiscard]] static auto restore(std::string_view raw)
            -> std::expected<PasswordHash, PasswordHashError>;

    [[nodiscard]] auto hash_sv() const & noexcept -> std::string_view;
    [[nodiscard]] auto hash_str() const & noexcept -> const std::string&;
};

} // namespace server::domain

#endif // SERVER_DOMAIN_PASSWORD_HASHER_HPP
