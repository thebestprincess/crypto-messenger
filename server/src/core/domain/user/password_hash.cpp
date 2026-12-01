#include "password_hash.hpp"

#include <algorithm>

namespace server::domain
{
namespace
{
[[nodiscard]]
constexpr auto is_valid_hash_char(unsigned char ch) noexcept
    -> bool
{
    return ch >= 0x21 && ch <= 0x7E;
}
} // namespace

PasswordHash::PasswordHash(
    std::string_view hash
)
    : hash_(hash)
{}

auto PasswordHash::restore(std::string_view hash)
    -> std::expected<PasswordHash, PasswordHashError>
{
    if (hash.empty())
    {
        return std::unexpected(PasswordHashError::Empty);
    }

    const bool all_valid {
        std::ranges::all_of(hash, [](char c) noexcept {
            return is_valid_hash_char(static_cast<unsigned char>(c));
        })
    };
    if (!all_valid)
    {
        return std::unexpected(PasswordHashError::InvalidChar);
    }

    return PasswordHash(std::string{ hash });
};


auto PasswordHash::hash_sv() const & noexcept
    -> std::string_view
{
    return hash_;
}

auto PasswordHash::hash_str() const & noexcept
    -> const std::string&
{
    return hash_;
}

} // namespace server::domain
