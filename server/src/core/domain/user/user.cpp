#include "user.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <utility>

namespace server::domain
{
User::User(
    shd::UserId user_id,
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
    shd::UserId user_id,
    Login login,
    PasswordHash hash
)
    -> User
{
    return User(user_id, std::move(login), std::move(hash), Status::Created);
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
    if (status_ == Status::Deleted || status_ == next)
    {
        return std::unexpected(UserError::InvalidTransition);
    }

    const bool allowed = [&]() noexcept -> bool
    {
        switch (status_)
        {
            case Status::Created:
                return next == Status::Active || next == Status::Deleted;
            case Status::Active:
                return next == Status::Blocked || next == Status::Deleted;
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

} // namespace server::domain
