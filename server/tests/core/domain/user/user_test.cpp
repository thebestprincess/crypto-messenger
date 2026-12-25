#include "core/support/fixtures.hpp"

#include <gtest/gtest.h>

namespace server::test
{
namespace
{

using domain::Role;
using domain::User;
using domain::UserError;

TEST(UserTest, CreatesUnpersistedUserAndPreservesCredentials)
{
    const auto user { User::create(login(), password_hash()) };
    EXPECT_FALSE(user.id());
    EXPECT_FALSE(user.is_active());
    EXPECT_EQ(user.status(), User::Status::Created);
    EXPECT_EQ(user.login(), login());
    EXPECT_EQ(user.password_hash().hash_sv(), encoded_hash);
}

TEST(UserTest, EnforcesPermissionsAndTerminalStatus)
{
    auto user { stored_user(alice, User::Status::Created) };
    EXPECT_EQ(user.id(), alice);
    EXPECT_EQ(user.block(Role::Admin), std::unexpected(UserError::InvalidTransition));
    ASSERT_EQ(user.activate(Role::User), true);
    EXPECT_TRUE(user.is_active());
    EXPECT_EQ(user.block(Role::User), std::unexpected(UserError::PermissionDenied));
    EXPECT_EQ(user.mark_deleted(Role::User), std::unexpected(UserError::PermissionDenied));
    EXPECT_TRUE(user.is_active());
    ASSERT_EQ(user.block(Role::Admin), true);
    EXPECT_EQ(user.activate(Role::Admin), std::unexpected(UserError::InvalidTransition));
    EXPECT_EQ(user.status(), User::Status::Blocked);
    ASSERT_EQ(user.mark_deleted(Role::Admin), true);
    EXPECT_EQ(user.activate(Role::Admin), std::unexpected(UserError::InvalidTransition));
    EXPECT_EQ(user.status(), User::Status::Deleted);
}

} // namespace
} // namespace server::test
