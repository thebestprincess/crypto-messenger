#include "core/support/fixtures.hpp"

#include <gtest/gtest.h>

namespace server::test
{
namespace
{

using domain::SecretChat;
using domain::SecretChatError;
using State = SecretChat::State;

TEST(SecretChatTest, RejectsSelfChatAndNamesOutsideAllowedLength)
{
    const auto self { SecretChat::create("private", alice, alice, {}) };
    ASSERT_FALSE(self);
    EXPECT_EQ(self.error(), SecretChatError::SelfChatNotAllowed);

    for (const auto& name : {std::string{}, std::string(SecretChat::name_length + 1, 'x')})
    {
        const auto chat { SecretChat::create(name, alice, bob, {}) };
        ASSERT_FALSE(chat);
        EXPECT_EQ(chat.error(), SecretChatError::InvalidName);
    }
    EXPECT_TRUE(SecretChat::create(std::string(SecretChat::name_length, 'x'), alice, bob, {}));
}

TEST(SecretChatTest, RejectsInvalidMembershipOnRestore)
{
    const auto restore = [](SecretChat::members_t members)
    {
        return SecretChat::restore(chat_id, "private", alice, State::Created, {},
                                   std::move(members));
    };
    const auto too_few { restore({chat_members().front()}) };
    ASSERT_FALSE(too_few);
    EXPECT_EQ(too_few.error(), SecretChatError::InvalidNumberOfMembers);

    using Member = domain::SecretChatMember;
    const auto duplicate { restore({Member::create(alice, Member::Role::Creator),
                                    Member::create(alice, Member::Role::Member)}) };
    ASSERT_FALSE(duplicate);
    EXPECT_EQ(duplicate.error(), SecretChatError::SelfChatNotAllowed);

    const auto no_creator { restore({Member::create(alice, Member::Role::Member),
                                     Member::create(bob, Member::Role::Member)}) };
    ASSERT_FALSE(no_creator);
    EXPECT_EQ(no_creator.error(), SecretChatError::InvalidMemberRoles);

    const auto two_creators { restore({Member::create(alice, Member::Role::Creator),
                                       Member::create(bob, Member::Role::Creator)}) };
    ASSERT_FALSE(two_creators);
    EXPECT_EQ(two_creators.error(), SecretChatError::InvalidMemberRoles);

    const auto wrong_creator { restore({Member::create(alice, Member::Role::Member),
                                        Member::create(bob, Member::Role::Creator)}) };
    ASSERT_FALSE(wrong_creator);
    EXPECT_EQ(wrong_creator.error(), SecretChatError::InvalidMemberRoles);
}

TEST(SecretChatTest, RestoresCreatorRegardlessOfMemberOrder)
{
    auto members { chat_members() };
    std::swap(members.front(), members.back());

    const auto chat { SecretChat::restore(chat_id, "private", alice, State::Created, {},
                                          std::move(members)) };
    ASSERT_TRUE(chat);
    EXPECT_EQ(chat->creator(), alice);
}

TEST(SecretChatTest, RestoresOnlyValidStateAndKeyCombinations)
{
    struct RestoreCase
    {
        State state;
        bool creator_has_key;
        bool peer_has_key;
        bool valid;
    };
    const RestoreCase cases[] {
        {State::Created, false, false, true},
        {State::Created, true, false, false},
        {State::Created, true, true, false},
        {State::Waiting_for_peer, false, false, false},
        {State::Waiting_for_peer, true, false, true},
        {State::Waiting_for_peer, false, true, true},
        {State::Waiting_for_peer, true, true, false},
        {State::Active, false, false, false},
        {State::Active, true, false, false},
        {State::Active, true, true, true},
        {State::Closed, false, false, true},
        {State::Closed, true, false, true},
        {State::Closed, true, true, true},
    };

    for (const auto& test : cases)
    {
        SCOPED_TRACE(testing::Message() << SecretChat::state_to_sv(test.state)
            << " creator has key: " << test.creator_has_key
            << " peer has key: " << test.peer_has_key);
        auto members { chat_members() };
        if (test.creator_has_key)
        {
            ASSERT_TRUE(members.front().set_key(key(std::byte{1})));
        }
        if (test.peer_has_key)
        {
            ASSERT_TRUE(members.back().set_key(key(std::byte{2})));
        }

        const auto chat { SecretChat::restore(chat_id, "private", alice, test.state, {},
                                              std::move(members)) };
        if (test.valid)
        {
            ASSERT_TRUE(chat);
            EXPECT_EQ(chat->state(), test.state);
            EXPECT_EQ(chat->members().front().public_key().has_value(), test.creator_has_key);
            EXPECT_EQ(chat->members().back().public_key().has_value(), test.peer_has_key);
        }
        else
        {
            ASSERT_FALSE(chat);
            EXPECT_EQ(chat.error(), SecretChatError::InvalidState);
        }
    }
}

TEST(SecretChatTest, ActivatesOnlyAfterBothMembersSubmitKeys)
{
    auto chat { stored_chat(State::Created) };
    EXPECT_EQ(chat.submit_dh_key(outsider, key(std::byte{3})),
              std::unexpected(SecretChatError::UnrelatedCaller));
    EXPECT_EQ(chat.state(), State::Created);
    ASSERT_EQ(chat.submit_dh_key(bob, key(std::byte{2})), true);
    EXPECT_EQ(chat.state(), State::Waiting_for_peer);
    EXPECT_EQ(chat.submit_dh_key(bob, key(std::byte{2})), false);
    EXPECT_EQ(chat.submit_dh_key(bob, key(std::byte{3})),
              std::unexpected(SecretChatError::AlreadyExists));
    EXPECT_EQ(chat.state(), State::Waiting_for_peer);
    ASSERT_EQ(chat.submit_dh_key(alice, key(std::byte{1})), true);
    EXPECT_EQ(chat.state(), State::Active);
}

TEST(SecretChatTest, OnlyMemberMayCloseAndClosedChatRejectsKeys)
{
    auto chat { stored_chat(State::Active) };
    EXPECT_EQ(chat.close(outsider), std::unexpected(SecretChatError::UnrelatedCaller));
    EXPECT_EQ(chat.state(), State::Active);
    ASSERT_EQ(chat.close(bob), true);
    EXPECT_EQ(chat.close(alice), std::unexpected(SecretChatError::InvalidTransition));
    EXPECT_EQ(chat.submit_dh_key(alice, key(std::byte{1})),
              std::unexpected(SecretChatError::InvalidState));
    EXPECT_EQ(chat.state(), State::Closed);
}

} // namespace
} // namespace server::test
