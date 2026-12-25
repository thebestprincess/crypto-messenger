#include "core/application/auth/register_user_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/auth_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(RegisterUserUseCaseTest, ForwardsCredentialsAndReturnsServiceResult)
{
    StrictMock<mock::RegisterUser> service;
    app::RegisterUserUseCase use_case { service };
    EXPECT_CALL(service, register_user(_)).WillOnce([](const ports::RegisterCommand& command)
    {
        EXPECT_EQ(command.login, "alice");
        EXPECT_EQ(command.password, "sample");
        return sender_id;
    });

    const auto result { use_case.execute({"alice", "sample"}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, sender_id);
}

TEST(RegisterUserUseCaseTest, PreservesRemoteError)
{
    StrictMock<mock::RegisterUser> service;
    app::RegisterUserUseCase use_case { service };
    EXPECT_CALL(service, register_user(_)).WillOnce(Return(failure()));

    const auto result { use_case.execute({"alice", "sample"}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::RemoteFailure);
    EXPECT_EQ(result.error().remote_status, 13);
}

} // namespace
} // namespace client::test
