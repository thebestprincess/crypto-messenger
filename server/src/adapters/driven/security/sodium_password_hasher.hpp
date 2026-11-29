#ifndef SERVER_ADAPTERS_DRIVEN_SODIUM_PASSWORD_HASHER_HPP
#define SERVER_ADAPTERS_DRIVEN_SODIUM_PASSWORD_HASHER_HPP

#include "core/ports/driven/password_hasher.hpp"

namespace server::adapters::driven
{

class SodiumPasswordHasher final : public ports::driven::IPasswordHasher
{
public:
    SodiumPasswordHasher();

    [[nodiscard]] auto hash(std::string_view raw) const noexcept
        -> std::expected<domain::PasswordHash, ports::driven::PasswordHasherError> override;

    [[nodiscard]] auto verify(
        std::string_view raw,
        const domain::PasswordHash& hash
    ) const noexcept -> std::expected<bool, ports::driven::PasswordHasherError> override;
};


} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_SODIUM_PASSWORD_HASHER_HPP
