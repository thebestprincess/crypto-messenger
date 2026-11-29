#include "password_hash.hpp"

namespace server::domain
{
PasswordHash::PasswordHash(
    std::string_view hash
)
    : hash_(hash)
{}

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
