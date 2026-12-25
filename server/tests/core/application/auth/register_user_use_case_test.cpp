#include "core/application/auth/register_user_use_case.hpp"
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

class RegisterUserUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockUserRepository> users;
    StrictMock<MockPasswordHasher> hasher;
    NiceMock<MockLogger> logger;
    app::RegisterUserUseCase use_case { users, hasher, logger };
};

TEST_F(RegisterUserUseCaseTest, SavesNewUserAndReturnsAssignedId)
{
    testing::InSequence order;
    EXPECT_CALL(users, find_by_login(login())).WillOnce(Return(std::nullopt));
    EXPECT_CALL(hasher, hash("password")).WillOnce(Return(password_hash()));
    EXPECT_CALL(users, save(_)).WillOnce([](const domain::User& user)
    {
        EXPECT_FALSE(user.id());
        EXPECT_EQ(user.status(), domain::User::Status::Created);
        EXPECT_EQ(user.login(), login());
        EXPECT_EQ(user.password_hash().hash_sv(), encoded_hash);
        return alice;
    });

    const auto result { use_case.execute({"alice", "password"}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->user_id, alice);
}

TEST_F(RegisterUserUseCaseTest, RejectsInvalidLoginBeforeCallingDependencies)
{
    EXPECT_EQ(use_case.execute({"a!", "password"}),
              std::unexpected(domain::AuthError::InvalidLoginFormat));
}

TEST_F(RegisterUserUseCaseTest, RejectsTakenLoginBeforeHashing)
{
    EXPECT_CALL(users, find_by_login(login()))
        .WillOnce(Return(stored_user(alice, domain::User::Status::Active)));

    EXPECT_EQ(use_case.execute({"alice", "password"}),
              std::unexpected(domain::AuthError::LoginAlreadyTaken));
}

TEST_F(RegisterUserUseCaseTest, RejectsInvalidPasswordWithoutSaving)
{
    EXPECT_CALL(users, find_by_login(login())).WillOnce(Return(std::nullopt));
    EXPECT_CALL(hasher, hash("")).WillOnce(
        Return(std::unexpected(PasswordHasherError::InvalidPasswordFormat)));

    EXPECT_EQ(use_case.execute({"alice", ""}),
              std::unexpected(domain::AuthError::InvalidPasswordFormat));
}

TEST_F(RegisterUserUseCaseTest, MapsDuplicateDuringSaveToTakenLogin)
{
    EXPECT_CALL(users, find_by_login(login())).WillOnce(Return(std::nullopt));
    EXPECT_CALL(hasher, hash("password")).WillOnce(Return(password_hash()));
    EXPECT_CALL(users, save(_)).WillOnce(Return(std::unexpected(domain::RepoError::AlreadyExists)));

    EXPECT_EQ(use_case.execute({"alice", "password"}),
              std::unexpected(domain::AuthError::LoginAlreadyTaken));
}

} // namespace
} // namespace server::test
