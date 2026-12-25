#include "core/application/messaging/get_chat_history_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/messaging_mocks.hpp"

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(GetChatHistoryUseCaseTest, UsesCombinedReadAndMarkReadOnlyWhenRequested)
{
    StrictMock<mock::LocalMessageRepository> messages;
    app::GetChatHistoryUseCase use_case {messages};
    EXPECT_CALL(messages, find_for_chat(chat_id)).WillOnce(Return(std::vector{local_message()}));
    EXPECT_CALL(messages, read_for_chat(chat_id)).WillOnce(Return(std::vector{local_message()}));

    for (const bool mark_read : {false, true})
    {
        const auto result { use_case.execute(chat_id, mark_read) };
        ASSERT_TRUE(result);
        ASSERT_EQ(result->size(), 1U);
        EXPECT_EQ(result->front().id(), message_id);
    }
}

TEST(GetChatHistoryUseCaseTest, MapsRepositoryFailure)
{
    StrictMock<mock::LocalMessageRepository> messages;
    app::GetChatHistoryUseCase use_case {messages};
    EXPECT_CALL(messages, read_for_chat(chat_id))
        .WillOnce(Return(std::unexpected(ports::driven::LocalMessageRepositoryError::StorageFailure)));

    const auto result { use_case.execute(chat_id, true) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::LocalStorage);
}

} // namespace
} // namespace client::test
