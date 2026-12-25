#include "core/domain/chat/local_chat.hpp"
#include "core/support/fixtures.hpp"
#include <limits>
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

using domain::LocalChat;
using domain::LocalChatError;

TEST(LocalChatTest, RejectsInvalidNameStateAndHistory)
{
    const auto empty { LocalChat::create(chat_id, peer_id, {}, State::Created, "") };
    ASSERT_FALSE(empty);
    EXPECT_EQ(empty.error(), LocalChatError::InvalidName);
    const auto name { std::string(LocalChat::name_length + 1, 'a') };
    EXPECT_EQ(LocalChat::validate_details({}, name), std::unexpected(LocalChatError::InvalidName));
    const auto invalid { LocalChat::create(chat_id, peer_id, {}, static_cast<State>(99), "private") };
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error(), LocalChatError::InvalidState);
    const auto history { LocalChat::restore(chat_id, peer_id, {}, State::Waiting_for_peer, 1, "private") };
    ASSERT_FALSE(history);
    EXPECT_EQ(history.error(), LocalChatError::InvalidHistory);
}

TEST(LocalChatTest, KeepsStateMonotonicAndCountsOnlyUnreadMessages)
{
    auto chat { local_chat(State::Created) };
    EXPECT_EQ(chat.record_message(true), std::unexpected(LocalChatError::InvalidState));
    ASSERT_TRUE(chat.transition_to(State::Active));
    ASSERT_TRUE(chat.record_message(false));
    EXPECT_EQ(chat.unread_count(), 0U);
    ASSERT_TRUE(chat.record_message(true));
    EXPECT_EQ(chat.unread_count(), 1U);
    ASSERT_TRUE(chat.transition_to(State::Closed));
    EXPECT_EQ(chat.record_message(true), std::unexpected(LocalChatError::Closed));
    EXPECT_EQ(chat.transition_to(State::Active), std::unexpected(LocalChatError::InvalidTransition));
    EXPECT_EQ(chat.state(), State::Closed);
    chat.mark_read();
    EXPECT_EQ(chat.unread_count(), 0U);
}

TEST(LocalChatTest, PreventsUnreadOverflow)
{
    constexpr auto max { std::numeric_limits<std::uint64_t>::max() };
    auto chat { local_chat(State::Active, max) };
    EXPECT_EQ(chat.record_message(true), std::unexpected(LocalChatError::UnreadOverflow));
    EXPECT_TRUE(chat.record_message(false));
    EXPECT_EQ(chat.unread_count(), max);
}

} // namespace
} // namespace client::test
