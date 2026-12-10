#include "secret_chat_member.hpp"

namespace server::domain
{

SecretChatMember::SecretChatMember(
    shd::UserId id,
    Role role,
    std::optional<shd::DhPublicKey> public_key
)
    : id_(id)
    , role_(role)
    , public_key_(std::move(public_key))
{}

auto SecretChatMember::create(
    shd::UserId id,
    Role role
) noexcept
    -> SecretChatMember
{
    return SecretChatMember(id, role, std::nullopt);
}

auto SecretChatMember::set_key(
    shd::DhPublicKey public_key
) noexcept
    -> bool
{
    if (public_key_)
    {
        return false;
    }

    public_key_ = std::move(public_key);
    return true;
}

auto SecretChatMember::id() const noexcept
    -> shd::UserId
{
    return id_;
}

auto SecretChatMember::role() const noexcept
    -> Role
{
    return role_;
}
auto SecretChatMember::public_key() const noexcept
    -> const std::optional<shd::DhPublicKey>&
{
    return public_key_;
}

} // namespace server::domain
