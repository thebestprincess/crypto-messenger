#include "core/application/friendship/get_friends_use_case.hpp"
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

class GetFriendsUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    NiceMock<MockLogger> logger;
    app::GetFriendsUseCase use_case { friendships, logger };
};

TEST_F(GetFriendsUseCaseTest, ReturnsRepositoryResultsForCaller)
{
    EXPECT_CALL(friendships, find_friends_for(alice))
        .WillOnce(Return(std::vector<ports::FriendInfoDto>{{bob, domain::Login::create("bobby").value()}}));

    const auto result { use_case.execute(alice) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->friend_list.size(), 1U);
    EXPECT_EQ(result->friend_list.front().user_id, bob);
    EXPECT_EQ(result->friend_list.front().login.login(), "bobby");
}

TEST_F(GetFriendsUseCaseTest, MapsRepositoryFailure)
{
    EXPECT_CALL(friendships, find_friends_for(alice))
        .WillOnce(Return(std::unexpected(domain::RepoError::DatabaseUnavailable)));

    EXPECT_EQ(use_case.execute(alice), std::unexpected(domain::FriendError::InternalError));
}

} // namespace
} // namespace server::test
