#pragma once

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

namespace client::test
{

inline constexpr auto chat_id { shd::ChatId::create(10).value() };
inline constexpr auto sender_id { shd::UserId::create(20).value() };
inline constexpr auto peer_id { shd::UserId::create(21).value() };
inline constexpr auto message_id { shd::MessageId::create(30).value() };
inline constexpr auto friendship_id { shd::FriendshipId::create(40).value() };
using State = domain::LocalChat::State;
using ErrorKind = domain::ServerErrorKind;

inline auto local_chat(
    State state = State::Active,
    std::uint64_t unread = 0
)
    -> domain::LocalChat
{
    return domain::LocalChat::restore(chat_id, peer_id, {}, state, unread, "private").value();
}

inline auto local_message()
    -> domain::LocalMessage
{
    return domain::LocalMessage::create(message_id, peer_id, chat_id, shd::TimestampTz{},
        std::string{"hello"}, domain::LocalMessage::Direction::Incoming).value();
}

inline auto public_key(std::byte value = std::byte{2})
    -> shd::DhPublicKey
{
    return shd::DhPublicKey::create(shd::DhPublicKey::key_t(shd::DhPublicKey::key_size, value)).value();
}

inline auto failure(ErrorKind kind = ErrorKind::RemoteFailure)
    -> std::unexpected<domain::ServerError>
{
    return std::unexpected(domain::ServerError{kind, "test failure", 13});
}

} // namespace client::test
