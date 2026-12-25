#include "core/application/auth/login_user_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/auth_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(LoginUserUseCaseTest, ForwardsCredentialsAndReturnsServiceResult)
{
    StrictMock<mock::LoginUser> service;
    app::LoginUserUseCase use_case { service };
    EXPECT_CALL(service, login_user(_)).WillOnce([](const ports::LoginCommand& command)
    {
        EXPECT_EQ(command.login, "alice");
        EXPECT_EQ(command.password, "sample");
        return shd::SessionToken{"issued-token"};
    });

    const auto result { use_case.execute({"alice", "sample"}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->expose(), "issued-token");
}

TEST(LoginUserUseCaseTest, PreservesRemoteError)
{
    StrictMock<mock::LoginUser> service;
    app::LoginUserUseCase use_case { service };
    EXPECT_CALL(service, login_user(_)).WillOnce(Return(failure()));

    const auto result { use_case.execute({"alice", "sample"}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(result.error().remote_status, 13);
}

} // namespace
} // namespace client::test
