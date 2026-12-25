#include "core/application/messaging/send_fragment_use_case.hpp"
#include "core/support/fixtures.hpp"
#include "core/support/messaging_mocks.hpp"
#include <array>

namespace client::test
{
namespace
{

using testing::_;
using testing::Return;
using testing::StrictMock;

TEST(SendFragmentUseCaseTest, RejectsEmptyAndOversizedCiphertextBeforeCallingRemote)
{
    StrictMock<mock::SendFragment> remote;
    app::SendFragmentUseCase use_case {remote};
    const shd::SessionToken token {"test-session"};
    const std::vector<std::byte> oversized(shd::EncryptedFragment::max_payload_bytes + 1);
    for (const auto payload : {std::span<const std::byte>{}, std::span<const std::byte>{oversized}})
    {
        const auto result { use_case.execute(token, {chat_id, message_id, 0, true,
            shd::EncryptedFragment::PayloadType::Text, std::nullopt, payload}) };
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().kind, ErrorKind::InvalidRequest);
    }
}

TEST(SendFragmentUseCaseTest, ForwardsValidFragmentAndPreservesServiceFailure)
{
    StrictMock<mock::SendFragment> remote;
    app::SendFragmentUseCase use_case {remote};
    const shd::SessionToken token {"test-session"};
    const std::array ciphertext {std::byte{1}};
    const ports::SendFragmentCommand fragment {chat_id, message_id, 0, true,
        shd::EncryptedFragment::PayloadType::Text, std::nullopt, ciphertext};
    EXPECT_CALL(remote, send_fragment(testing::Ref(token), testing::Ref(fragment), _))
        .WillOnce(Return(sender_id))
        .WillOnce(Return(failure()));

    EXPECT_TRUE(use_case.execute(token, fragment));
    const auto result { use_case.execute(token, fragment) };
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().kind, ErrorKind::RemoteFailure);
}

} // namespace
} // namespace client::test
