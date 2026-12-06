#include "user.hpp"
#include "core/domain/user/login.hpp"
#include "shared/ids.hpp"

#include <magic_enum/magic_enum.hpp>

#include <expected>
#include <utility>

namespace server::domain
{
auto User::status_from_string(std::string_view status)
    -> std::optional<Status>
{
    return magic_enum::enum_cast<Status>(status, magic_enum::case_insensitive);
}

auto User::status_to_sv(Status status)
    -> std::string_view
{
    switch (status)
    {
        case Status::Created:
            return "created";
        case Status::Active:
            return "active";
        case Status::Blocked:
            return "blocked";
        case Status::Deleted:
            return "deleted";
    }
    std::unreachable();
}

User::User(
    std::optional<shd::UserId> user_id,
    Login login,
    PasswordHash hash,
    Status status
) noexcept
    : user_id_(user_id)
    , login_(std::move(login))
    , hash_(std::move(hash))
    , status_(status)
{}

[[nodiscard]]
auto User::create(
    Login login,
    PasswordHash hash
)
    -> User
{
    return User(std::nullopt, std::move(login), std::move(hash), Status::Created);
}

auto User::restore(
    shd::UserId user_id,
    Login login,
    PasswordHash hash,
    Status status
)
    -> User
{
    return User(user_id, std::move(login), std::move(hash), status);
}

auto User::transition_to(
    Status next,
    Role actor_role,
    bool requires_admin
)
    -> std::expected<bool, UserError>
{
    if (requires_admin && actor_role != Role::Admin)
    {
        return std::unexpected(UserError::PermissionDenied);
    }
    if (status_ == Status::Deleted)
    {
        return std::unexpected(UserError::InvalidTransition);
    }

    const bool allowed = [&]() noexcept -> bool
    {
        switch (status_)
        {
            case Status::Created:
                return next == Status::Active
                    || next == Status::Deleted;
            case Status::Active:
                return next == Status::Blocked
                    || next == Status::Active
                    || next == Status::Deleted;
            case Status::Blocked:
                return next == Status::Deleted;
            case Status::Deleted:
                return false;
        }
        return false;
    }();
    if (!allowed)
    {
        return std::unexpected(UserError::InvalidTransition);
    }

    status_ = next;
    return true;
}

auto User::activate(Role actor_role)
    -> std::expected<bool, UserError>
{
    return transition_to(Status::Active, actor_role, /*requires_admin=*/false);
}

auto User::block(Role actor_role)
    -> std::expected<bool, UserError>
{
    return transition_to(Status::Blocked, actor_role, /*requires_admin=*/true);
}

auto User::mark_deleted(Role actor_role)
    -> std::expected<bool, UserError>
{
    return transition_to(Status::Deleted, actor_role, /*requires_admin=*/true);
}

auto operator==(
    const User& lhs,
    const User& rhs
) noexcept -> bool
{
    return lhs.user_id_ == rhs.user_id_;
}

auto User::id() const noexcept
    -> std::optional<shd::UserId>
{
    return user_id_;
}

auto User::login() const noexcept
    -> const Login&
{
    return login_;
}

auto User::password_hash() const noexcept
    -> const PasswordHash&
{
    return hash_;
}

auto User::status() const noexcept
    -> Status
{
    return status_;
}

auto User::is_active() const noexcept
    -> bool
{
    return status_ == Status::Active;
}

} // namespace server::domain
