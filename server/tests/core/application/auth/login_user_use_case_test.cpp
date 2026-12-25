#include "core/application/auth/login_user_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/mocks.hpp"

namespace server::test
{
namespace
{

using testing::_;
using testing::NiceMock;
using testing::Return;
using testing::StrictMock;

class LoginUserUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockUserRepository> users;
    StrictMock<MockPasswordHasher> hasher;
    StrictMock<MockSessionTokenService> tokens;
    NiceMock<MockLogger> logger;
    app::LoginUserUseCase use_case { users, hasher, logger, tokens };
};

TEST_F(LoginUserUseCaseTest, ActivatesUserBeforeIssuingSessionToken)
{
    testing::InSequence order;
    EXPECT_CALL(users, find_by_login(login()))
        .WillOnce(Return(stored_user(alice, domain::User::Status::Created)));
    EXPECT_CALL(hasher, verify("password", _))
        .WillOnce([](std::string_view, const domain::PasswordHash& hash)
        {
            EXPECT_EQ(hash.hash_sv(), encoded_hash);
            return true;
        });
    EXPECT_CALL(users, save(_)).WillOnce([](const domain::User& user)
    {
        EXPECT_TRUE(user.is_active());
        EXPECT_EQ(user.id(), alice);
        return alice;
    });
    EXPECT_CALL(tokens, issue_token(alice)).WillOnce(Return(std::string{"session-token"}));

    const auto result { use_case.execute({"alice", "password"}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->session_token, "session-token");
}

TEST_F(LoginUserUseCaseTest, RejectsUnknownAndBlockedUsers)
{
    EXPECT_CALL(users, find_by_login(login()))
        .WillOnce(Return(std::nullopt))
        .WillOnce(Return(stored_user(alice, domain::User::Status::Blocked)));

    EXPECT_EQ(use_case.execute({"alice", "password"}),
              std::unexpected(domain::AuthError::UserDoesntExist));
    EXPECT_EQ(use_case.execute({"alice", "password"}),
              std::unexpected(domain::AuthError::BlockedUser));
}

TEST_F(LoginUserUseCaseTest, RejectsWrongPasswordWithoutSavingOrIssuingToken)
{
    EXPECT_CALL(users, find_by_login(login()))
        .WillOnce(Return(stored_user(alice, domain::User::Status::Active)));
    EXPECT_CALL(hasher, verify("wrong", _)).WillOnce(Return(false));

    EXPECT_EQ(use_case.execute({"alice", "wrong"}),
              std::unexpected(domain::AuthError::InvalidLoginOrPassword));
}

TEST_F(LoginUserUseCaseTest, DoesNotIssueTokenWhenSavingActivationFails)
{
    EXPECT_CALL(users, find_by_login(login()))
        .WillOnce(Return(stored_user(alice, domain::User::Status::Created)));
    EXPECT_CALL(hasher, verify("password", _)).WillOnce(Return(true));
    EXPECT_CALL(users, save(_)).WillOnce(Return(std::unexpected(domain::RepoError::SaveFailure)));

    EXPECT_EQ(use_case.execute({"alice", "password"}),
              std::unexpected(domain::AuthError::InternalError));
}

} // namespace
} // namespace server::test
