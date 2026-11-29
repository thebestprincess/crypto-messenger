#ifndef SERVER_PORTS_DRIVEN_PASSWORD_HASHER_HPP
#define SERVER_PORTS_DRIVEN_PASSWORD_HASHER_HPP

#include "core/domain/user/password_hash.hpp"

#include <expected>
#include <string_view>

namespace server::ports::driven
{
enum class PasswordHasherError : std::uint8_t
{
    InvalidPasswordFormat,
    MemoryAllocationFailure,
    VerificationFailure,
};

class IPasswordHasher
{
public:
    virtual ~IPasswordHasher() = default;

    [[nodiscard]]
    virtual auto hash(std::string_view raw) const noexcept
        -> std::expected<domain::PasswordHash, PasswordHasherError> = 0;

    [[nodiscard]]
    virtual auto verify(
        std::string_view raw,
        const domain::PasswordHash& hash
    ) const noexcept -> std::expected<bool, PasswordHasherError> = 0;

protected:
    [[nodiscard]]
    static auto wrap_hash(std::string encoded) noexcept -> domain::PasswordHash
    {
        return domain::PasswordHash(std::move(encoded));
    }
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_PASSWORD_HASHER_HPP
