#pragma once

#include "core/domain/friendship/friendship.hpp"
#include "core/domain/secret_chat/secret_chat.hpp"
#include "core/domain/user/user.hpp"

namespace server::test
{

inline constexpr auto alice { shd::UserId::create(1).value() };
inline constexpr auto bob { shd::UserId::create(2).value() };
inline constexpr auto outsider { shd::UserId::create(3).value() };
inline constexpr auto friendship_id { shd::FriendshipId::create(10).value() };
inline constexpr auto chat_id { shd::ChatId::create(20).value() };
inline constexpr auto message_id { shd::MessageId::create(30).value() };
inline constexpr std::string_view encoded_hash { "$test$hash" };

inline auto login()
    -> domain::Login
{
    return domain::Login::create("alice").value();
}

inline auto password_hash()
    -> domain::PasswordHash
{
    return domain::PasswordHash::restore(encoded_hash).value();
}

inline auto stored_user(
    shd::UserId id,
    domain::User::Status status
)
    -> domain::User
{
    return domain::User::restore(id, login(), password_hash(), status);
}

inline auto stored_friendship(
    domain::Friendship::Status status,
    std::optional<shd::UserId> blocker = {}
)
    -> domain::Friendship
{
    return domain::Friendship::restore(friendship_id, alice, bob, blocker, status);
}

inline auto key_bytes(std::byte value)
    -> shd::DhPublicKey::key_t
{
    return shd::DhPublicKey::key_t(shd::DhPublicKey::key_size, value);
}

inline auto key(std::byte value)
    -> shd::DhPublicKey
{
    return shd::DhPublicKey::create(key_bytes(value)).value();
}

inline auto chat_members()
    -> domain::SecretChat::members_t
{
    using Member = domain::SecretChatMember;
    return { Member::create(alice, Member::Role::Creator),
             Member::create(bob, Member::Role::Member) };
}

inline auto stored_chat(
    domain::SecretChat::State state,
    shd::ChatConfig config = {}
)
    -> domain::SecretChat
{
    using State = domain::SecretChat::State;
    auto members { chat_members() };
    if (state == State::Waiting_for_peer || state == State::Active)
    {
        static_cast<void>(members[0].set_key(key(std::byte{1})));
    }
    if (state == State::Active)
    {
        static_cast<void>(members[1].set_key(key(std::byte{2})));
    }
    return domain::SecretChat::restore(chat_id, "private", alice, state, config,
                                       std::move(members)).value();
}

} // namespace server::test
