#ifndef SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_HPP
#define SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_HPP

#include "core/domain/secret_chat/secret_chat_member.hpp"
#include "shared/chat_config.hpp"
#include "shared/dh_public_key.hpp"
#include "shared/ids.hpp"

#include <cstddef>
#include <expected>
#include <magic_enum/magic_enum.hpp>

#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace server::domain
{

enum class SecretChatError
{
    InvalidTransition,
    UnrelatedCaller,
    InvalidState,
    SelfChatNotAllowed,
    AlreadyExists,
    UnableToSetKey,
    InvalidName,
    InvalidNumberOfMembers,
    InvalidMemberRoles,
};

class SecretChat final
{
public:
    enum class State : std::uint8_t
    {
        Created,
        Waiting_for_peer,
        Active,
        Closed,
    };

    [[nodiscard]]
    static constexpr auto state_from_string(std::string_view state) noexcept
        -> std::optional<State>
    {
        return magic_enum::enum_cast<State>(state, magic_enum::case_insensitive);
    }

    [[nodiscard]]
    static constexpr auto state_to_sv(State state) noexcept
        -> std::string_view
    {
        switch(state)
        {
        case State::Created:
            return "created";
        case State::Waiting_for_peer:
            return "waiting_for_peer";
        case State::Active:
            return "active";
        case State::Closed:
            return "closed";
        }
        std::unreachable();
    }

public:
    static constexpr std::size_t max_members { 2UZ };
    static constexpr std::size_t name_length { 32UZ };
    using members_t = std::vector<SecretChatMember>;
    using members_view = std::span<const SecretChatMember>;

private:
    std::optional<shd::ChatId> id_;
    std::string name_;
    shd::UserId creator_;
    State state_;
    shd::ChatConfig config_;
    members_t members_;

    SecretChat(
        std::optional<shd::ChatId> id,
        std::string_view name,
        shd::UserId creator,
        State state,
        shd::ChatConfig config,
        members_t members
    );

    [[nodiscard]]
    auto transition_to(State next) noexcept
        -> std::expected<bool, SecretChatError>;

    [[nodiscard]]
    auto update_state()
        -> std::expected<bool, SecretChatError>;

    [[nodiscard]]
    auto is_user_member(shd::UserId caller) const noexcept
        -> bool;

public:
    [[nodiscard]]
    static auto create(
        std::string_view name,
        shd::UserId creator,
        shd::UserId peer,
        shd::ChatConfig config
    ) -> std::expected<SecretChat, SecretChatError>;

    [[nodiscard]]
    static auto restore(
        shd::ChatId id,
        std::string_view name,
        shd::UserId creator,
        State state,
        shd::ChatConfig config,
        members_t members
    ) -> std::expected<SecretChat, SecretChatError>;

    [[nodiscard]]
    auto submit_dh_key(
        shd::UserId caller,
        shd::DhPublicKey key
    ) noexcept -> std::expected<bool, SecretChatError>;

    [[nodiscard]]
    auto close(shd::UserId caller) noexcept
        -> std::expected<bool, SecretChatError>;

public:

    [[nodiscard]] auto id() const noexcept -> std::optional<shd::ChatId>;
    [[nodiscard]] auto name() const noexcept -> std::string_view;
    [[nodiscard]] auto creator() const noexcept -> shd::UserId;
    [[nodiscard]] auto state() const noexcept -> State;
    [[nodiscard]] auto config() const noexcept -> shd::ChatConfig;
    [[nodiscard]] auto members() const noexcept -> members_view;

private:
    [[nodiscard]] static auto check_unique_members(members_view members) noexcept -> bool;
    [[nodiscard]] static auto check_member_roles(members_view members, shd::UserId creator) noexcept -> bool;
    [[nodiscard]] static auto check_keys_for_state(members_view members, State state) noexcept -> bool;
};

} // namespace server::domain


#endif // SERVER_DOMAIN_SECRET_CHAT_SECRET_CHAT_HPP
