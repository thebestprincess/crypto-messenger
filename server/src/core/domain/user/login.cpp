#include "login.hpp"

#include <algorithm>

namespace
{

constexpr auto is_valid_char(unsigned char c) noexcept
    -> bool
{
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           (c == '_');
}

constexpr auto is_valid_chars(std::string_view str) noexcept
    -> bool
{
    return std::ranges::all_of(str, is_valid_char);
}

} // namespace

namespace server::domain
{

Login::Login(std::string_view login)
    : login_(login)
{}

auto Login::create(std::string_view login)
    -> std::expected<Login, LoginError>
{
    if (login.empty())
    {
        return std::unexpected(LoginError::IsEmpty);
    }

    if (login.size() < min_length || login.size() > max_length)
    {
        return std::unexpected(LoginError::InvalidSize);
    }

    if (!is_valid_chars(login))
    {
        return std::unexpected(LoginError::InvalidChar);
    }

    return Login(login);
}

auto Login::login() const noexcept
    -> std::string_view
{
    return login_;
}

} // namespace server::domain
