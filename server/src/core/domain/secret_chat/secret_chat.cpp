#include "secret_chat.hpp"
#include "core/domain/secret_chat/secret_chat_member.hpp"

#include <algorithm>
#include <expected>
#include <utility>

namespace server::domain
{
SecretChat::SecretChat(
    std::optional<shd::ChatId> id,
    std::string_view name,
    shd::UserId creator,
    State state,
    shd::ChatConfig config,
    members_t members
)
    : id_(id)
    , name_(name)
    , creator_(creator)
    , state_(state)
    , config_(config)
    , members_(std::move(members))
{}

auto SecretChat::transition_to(
    State next
) noexcept
    -> std::expected<bool, SecretChatError>
{
    if (state_ == State::Closed)
    {
        return std::unexpected(SecretChatError::InvalidTransition);
    }

    const bool allowed = [&]() noexcept -> bool
    {
        switch (state_)
        {
            case State::Created:
                return next == State::Waiting_for_peer
                    || next == State::Closed;
            case State::Waiting_for_peer:
                return next == State::Active
                    || next == State::Closed;
            case State::Active:
                return next == State::Closed;
            case State::Closed:
                return false;
        }
        return false;
    }();
    if (!allowed)
    {
        return std::unexpected(SecretChatError::InvalidTransition);
    }

    state_ = next;
    return true;
}

auto SecretChat::update_state()
    -> std::expected<bool, SecretChatError>
{
    switch (state_)
    {
        case State::Created:
            return transition_to(State::Waiting_for_peer);
        case State::Waiting_for_peer:
            return transition_to(State::Active);
        case State::Active:
        case State::Closed:
            return false;
    }
    std::unreachable();
}

auto SecretChat::is_user_member(shd::UserId caller) const noexcept
    -> bool
{
    for (const auto& member : members_)
    {
        if (caller == member.id())
        {
            return true;
        }
    }
    return false;
}

[[nodiscard]]
auto SecretChat::create(
    std::string_view name,
    shd::UserId creator,
    shd::UserId peer,
    shd::ChatConfig config
)
    -> std::expected<SecretChat, SecretChatError>
{
    members_t members{};
    members.reserve(max_members);

    members.push_back(SecretChatMember::create(creator, SecretChatMember::Role::Creator));
    members.push_back(SecretChatMember::create(peer, SecretChatMember::Role::Member));

    if (!check_unique_members(members))
    {
        return std::unexpected(SecretChatError::SelfChatNotAllowed);
    }

    if (name.size() < 1UZ || name.size() > name_length)
    {
        return std::unexpected(SecretChatError::InvalidName);
    }

    return SecretChat(std::nullopt, name, creator, State::Created, config, std::move(members));
}

auto SecretChat::restore(
    shd::ChatId id,
    std::string_view name,
    shd::UserId creator,
    State state,
    shd::ChatConfig config,
    members_t members
)
    -> std::expected<SecretChat, SecretChatError>
{
    if (members.size() != max_members)
    {
        return std::unexpected(SecretChatError::InvalidNumberOfMembers);
    }
    if (!check_unique_members(members))
    {
        return std::unexpected(SecretChatError::SelfChatNotAllowed);
    }
    if (!check_member_roles(members))
    {
        return std::unexpected(SecretChatError::NoCreator);
    }

    if (name.size() < 1UZ || name.size() > name_length)
    {
        return std::unexpected(SecretChatError::InvalidName);
    }

    return SecretChat(id, name, creator, state, config, std::move(members));
}

[[nodiscard]]
auto SecretChat::submit_dh_key(
    shd::UserId caller,
    shd::DhPublicKey key
) noexcept
    -> std::expected<bool, SecretChatError>
{
    if (state_ == State::Closed)
    {
        return std::unexpected(SecretChatError::InvalidState);
    }

    for (auto& member : members_)
    {
        if (caller != member.id())
        {
            continue;
        }

        if (const auto& saved_key { member.public_key() }; saved_key)
        {
            if (std::ranges::equal(saved_key->key(), key.key()))
            {
                return false;
            }
            return std::unexpected(SecretChatError::AlreadyExists);
        }

        if (state_ == State::Active)
        {
            return std::unexpected(SecretChatError::InvalidState);
        }

        if (!member.set_key(std::move(key)))
        {
            return std::unexpected(SecretChatError::UnableToSetKey);
        }

        return update_state();
    }

    return std::unexpected(SecretChatError::UnrelatedCaller);
}

[[nodiscard]]
auto SecretChat::close(shd::UserId caller) noexcept
    -> std::expected<bool, SecretChatError>
{
    if (!is_user_member(caller))
    {
        return std::unexpected(SecretChatError::UnrelatedCaller);
    }

    return transition_to(State::Closed);
}

auto SecretChat::id() const noexcept
    -> std::optional<shd::ChatId>
{
    return id_;
}

auto SecretChat::name() const noexcept
    -> std::string_view
{
    return name_;
}

auto SecretChat::creator() const noexcept
    -> shd::UserId
{
    return creator_;
}

auto SecretChat::state() const noexcept
    -> State
{
    return state_;
}

auto SecretChat::config() const noexcept
    -> shd::ChatConfig
{
    return config_;
}

auto SecretChat::members() const noexcept
    -> members_view
{
    return members_;
}

auto SecretChat::check_unique_members(members_view members) noexcept
    -> bool
{
    if (members.size() < 2)
    {
        return true;
    }

    for (auto l { 0UZ }; l < max_members - 1UZ; ++l)
    {
        for (auto r { l + 1UZ }; r < max_members; ++r)
        {
            if (members[l].id() == members[r].id())
            {
                return false;
            }
        }
    }

    return true;
}

auto SecretChat::check_member_roles(members_view members) noexcept
    -> bool
{
    bool has_creator { false };
    for (const auto& member : members)
    {
        if (member.role() == SecretChatMember::Role::Creator)
        {
            has_creator = true;
            break;
        }
    }

    return has_creator;
}

} // namespace server::domain
