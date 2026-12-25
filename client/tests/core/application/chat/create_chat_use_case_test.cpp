#include "core/application/chat/create_chat_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/chat_mocks.hpp"
#include "core/application/chat/local_chat_sync.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

class CreateChatUseCaseTest : public testing::Test
{
protected:
    StrictMock<mock::CreateChat> remote;
    StrictMock<mock::GetMyChats> list;
    StrictMock<mock::LocalChatRepository> repository;
    app::LocalChatSync sync { list, repository };
    app::CreateChatUseCase use_case { remote, sync };
    const shd::SessionToken token {"test-session"};
};

TEST_F(CreateChatUseCaseTest, SavesNewLocalChatUsingServerId)
{
    using RepoError = ports::driven::LocalChatRepositoryError;
    testing::InSequence order;
    EXPECT_CALL(remote, create_chat(testing::Ref(token), _))
        .WillOnce([](const auto&, const ports::CreateChatCommand& command)
        {
            EXPECT_EQ(command.peer, peer_id);
            EXPECT_EQ(command.name, "private");
            return chat_id;
        });
    EXPECT_CALL(repository, find_by_id(chat_id)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(repository, save(_)).WillOnce([](const domain::LocalChat& chat)
    {
        EXPECT_EQ(chat.id(), chat_id);
        EXPECT_EQ(chat.peer(), peer_id);
        EXPECT_EQ(chat.name(), "private");
        EXPECT_EQ(chat.state(), State::Created);
        return std::expected<void, RepoError>{};
    });

    const auto result { use_case.execute(token, {peer_id, "private", {}}) };
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, chat_id);
}

TEST_F(CreateChatUseCaseTest, RejectsEmptyNameBeforeRemoteCall)
{
    const auto result { use_case.execute(token, {peer_id, "", {}}) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::InvalidRequest);
}

} // namespace
} // namespace client::test
