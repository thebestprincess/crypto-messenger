#include "core/application/secret_chat/disconnect_from_chat_use_case.hpp"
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

class DisconnectFromChatUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockChatConnectionRegistry> connections;
    StrictMock<MockMessageBroker> broker;
    NiceMock<MockLogger> logger;
    std::mutex delivery_mutex;
    app::DisconnectFromChatUseCase use_case { connections, logger, broker, delivery_mutex };
};

TEST_F(DisconnectFromChatUseCaseTest, CancelsTransfersAfterDetachingCaller)
{
    testing::InSequence order;
    EXPECT_CALL(connections, detach(chat_id, alice)).WillOnce(Return(true));
    EXPECT_CALL(broker, cancel_files_for_disconnect(chat_id, alice));

    EXPECT_TRUE(use_case.execute({alice, chat_id}));
}

TEST_F(DisconnectFromChatUseCaseTest, AlreadyDetachedCallerDoesNotCancelTransfersAgain)
{
    EXPECT_CALL(connections, detach(chat_id, alice)).WillOnce(Return(false));

    EXPECT_TRUE(use_case.execute({alice, chat_id}));
}

TEST_F(DisconnectFromChatUseCaseTest, MapsRegistryErrorWithoutCancellingTransfers)
{
    EXPECT_CALL(connections, detach(chat_id, alice))
        .WillOnce(Return(std::unexpected(domain::RegistryError::DetachFailure)));

    EXPECT_EQ(use_case.execute({alice, chat_id}), std::unexpected(domain::ChatError::InternalError));
}

} // namespace
} // namespace server::test
