#ifndef SERVER_DOMAIN_USER_USER_HPP
#define SERVER_DOMAIN_USER_USER_HPP

#include "core/domain/user/password_hash.hpp"
#include "core/domain/user/login.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <optional>

namespace server::domain
{
enum class Role : std::uint8_t
{
    User,
    Admin,
};

enum class UserError : std::uint8_t
{
    InvalidTransition,
    PermissionDenied,
    InvalidRestore,
    InvalidStatus,
};


class User final
{
public:
    enum class Status : std::uint8_t
    {
        Created,
        Active,
        Blocked,
        Deleted,
    };

    [[nodiscard]] static auto status_from_string(std::string_view status)
        -> std::optional<Status>;

    [[nodiscard]] static auto status_to_sv(Status status)
        -> std::string_view;
private:
    std::optional<shd::UserId> user_id_;
    Login login_;
    PasswordHash hash_;
    Status status_;

    User(
        std::optional<shd::UserId> user_id,
        Login login,
        PasswordHash hash,
        Status status
    ) noexcept;

    [[nodiscard]]
    auto transition_to(
        Status next,
        Role actor_role,
        bool requires_admin
    ) -> std::expected<bool, UserError>;

public:
    [[nodiscard]]
    static auto create(
        Login login,
        PasswordHash hash
    ) -> User;

    [[nodiscard]]
    static auto restore(
        shd::UserId user_id,
        Login login,
        PasswordHash hash,
        Status status
    ) -> User;

    [[nodiscard]] auto activate(Role actor_role) -> std::expected<bool, UserError>;
    [[nodiscard]] auto block(Role actor_role) -> std::expected<bool, UserError>;
    [[nodiscard]] auto mark_deleted(Role actor_role) -> std::expected<bool, UserError>;

    [[nodiscard]] auto id() const noexcept -> std::optional<shd::UserId>;
    [[nodiscard]] auto login() const noexcept -> const Login&;
    [[nodiscard]] auto password_hash() const noexcept -> const PasswordHash&;
    [[nodiscard]] auto status() const noexcept -> Status;
    [[nodiscard]] auto is_active() const noexcept -> bool;

    friend auto operator==(const User& lhs, const User& rhs) noexcept -> bool;
};

} // namespace server::domain

#endif // SERVER_DOMAIN_USER_USER_HPP
