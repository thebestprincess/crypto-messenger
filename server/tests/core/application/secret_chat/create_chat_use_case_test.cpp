#include "core/application/secret_chat/create_chat_use_case.hpp"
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

class CreateChatUseCaseTest : public testing::Test
{
protected:
    StrictMock<MockFriendshipRepository> friendships;
    StrictMock<MockSecretChatRepository> chats;
    NiceMock<MockLogger> logger;
    app::CreateChatUseCase use_case { friendships, chats, logger };
    ports::driving::CreateChatRequest request {
        alice, bob, "private",
        {ports::CipherAlgorithm::CIPHER_ALGORITHM_CAMELLIA192,
         ports::CipherMode::CIPHER_MODE_CBC,
         ports::PaddingMode::PADDING_MODE_PKCS7}
    };
};

TEST_F(CreateChatUseCaseTest, SavesChatWithMappedConfigForAcceptedContact)
{
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Accepted)));
    EXPECT_CALL(chats, save(_)).WillOnce([](const domain::SecretChat& chat)
    {
        EXPECT_FALSE(chat.id());
        EXPECT_EQ(chat.creator(), alice);
        EXPECT_EQ(chat.name(), "private");
        EXPECT_EQ(chat.state(), domain::SecretChat::State::Created);
        EXPECT_EQ(chat.config().algorithm(), shd::Algorithm::Camellia192);
        EXPECT_EQ(chat.config().mode(), shd::Mode::CBC);
        EXPECT_EQ(chat.config().pad(), shd::Padding::PKCS7);
        return chat_id;
    });

    const auto result { use_case.execute(request) };
    ASSERT_TRUE(result);
    EXPECT_EQ(result->chat, chat_id);
}

TEST_F(CreateChatUseCaseTest, RejectsIncompatibleAndUnspecifiedConfigBeforeRepositoryAccess)
{
    request.config.mode = ports::CipherMode::CIPHER_MODE_CTR;
    EXPECT_EQ(use_case.execute(request), std::unexpected(domain::ChatError::InvalidConfig));

    request.config.mode = ports::CipherMode::CIPHER_MODE_CBC;
    request.config.padding = ports::PaddingMode::PADDING_MODE_UNSPECIFIED;
    EXPECT_EQ(use_case.execute(request), std::unexpected(domain::ChatError::InvalidConfig));
}

TEST_F(CreateChatUseCaseTest, RejectsPendingContactWithoutSaving)
{
    EXPECT_CALL(friendships, find_between(alice, bob)).WillOnce(
        Return(stored_friendship(domain::Friendship::Status::Pending)));

    EXPECT_EQ(use_case.execute(request),
              std::unexpected(domain::ChatError::PeerIsNotAnAcceptedContact));
}

} // namespace
} // namespace server::test
