#ifndef SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_MEMBER_HPP
#define SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_MEMBER_HPP

#include "shared/ids.hpp"
#include "shared/dh_public_key.hpp"

#include <magic_enum/magic_enum.hpp>

#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace server::domain
{

class SecretChatMember final
{
public:
    enum class Role : std::uint8_t
    {
        Creator,
        Member,
    };

    [[nodiscard]]
    static constexpr auto role_from_string(std::string_view role) noexcept
        -> std::optional<Role>
    {
        return magic_enum::enum_cast<Role>(role, magic_enum::case_insensitive);
    }

    [[nodiscard]]
    static constexpr auto role_to_sv(Role role) noexcept
        -> std::string_view
    {
        switch(role)
        {
        case Role::Creator:
            return "creator";
        case Role::Member:
            return "member";
        }
        std::unreachable();
    }

private:
    shd::UserId id_;
    Role role_;
    std::optional<shd::DhPublicKey> public_key_;

    SecretChatMember(
        shd::UserId id,
        Role role,
        std::optional<shd::DhPublicKey> public_key
    );

public:
    [[nodiscard]]
    static auto create(
        shd::UserId id,
        Role role
    ) noexcept -> SecretChatMember;

    auto set_key(
        shd::DhPublicKey public_key
    ) noexcept -> bool;

public:
    [[nodiscard]] auto id() const noexcept -> shd::UserId;
    [[nodiscard]] auto role() const noexcept -> Role;
    [[nodiscard]] auto public_key() const noexcept -> const std::optional<shd::DhPublicKey>&;
};

} // namespace server::domain

#endif // SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_MEMBER_HPP
