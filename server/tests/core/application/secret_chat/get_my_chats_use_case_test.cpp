#include "core/application/secret_chat/get_my_chats_use_case.hpp"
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

class GetMyChatsUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockSecretChatRepository> chats;
    NiceMock<MockLogger> logger;
    app::GetMyChatsUseCase use_case { chats, logger };
};

TEST_F(GetMyChatsUseCaseTest, ReturnsStoredChatSummariesForCaller)
{
    const ports::ChatSummaryDto summary {
        chat_id, bob, "private", domain::SecretChat::State::Closed, {}
    };
    EXPECT_CALL(chats, find_summaries_for(alice))
        .WillOnce(Return(std::vector{summary}));

    const auto result { use_case.execute({alice}) };
    ASSERT_TRUE(result);
    ASSERT_EQ(result->chats.size(), 1U);
    const auto& actual { result->chats.front() };
    EXPECT_EQ(actual.chat_id, summary.chat_id);
    EXPECT_EQ(actual.peer_id, summary.peer_id);
    EXPECT_EQ(actual.name, summary.name);
    EXPECT_EQ(actual.state, summary.state);
    EXPECT_EQ(actual.config, summary.config);
}

TEST_F(GetMyChatsUseCaseTest, MapsRepositoryFailure)
{
    EXPECT_CALL(chats, find_summaries_for(alice))
        .WillOnce(Return(std::unexpected(domain::RepoError::DatabaseUnavailable)));

    EXPECT_EQ(use_case.execute({alice}), std::unexpected(domain::ChatError::InternalError));
}

} // namespace
} // namespace server::test
