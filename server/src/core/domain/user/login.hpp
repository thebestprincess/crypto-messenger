#ifndef SERVER_DOMAIN_USER_LOGIN_HPP
#define SERVER_DOMAIN_USER_LOGIN_HPP

#include <expected>
#include <cstdint>
#include <string>
#include <string_view>

namespace server::domain
{

enum class LoginError : std::uint8_t
{
    IsEmpty,
    InvalidSize,
    InvalidChar,
};

class Login final
{
public:
    static constexpr std::size_t min_length = 4UZ;
    static constexpr std::size_t max_length = 20UZ;

private:
    std::string login_;

    Login(std::string_view login);

public:
    [[nodiscard]]
    static auto create(std::string_view login)
        -> std::expected<Login, LoginError>;

    [[nodiscard]] auto login() const noexcept -> std::string_view;

    [[nodiscard]]
    friend auto operator==(const Login&, const Login&) noexcept -> bool = default;
};

} // namespace server::domain

#endif // SERVER_DOMAIN_USER_LOGIN_HPP
