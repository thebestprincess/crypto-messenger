#include "shared/transfer_id.hpp"

#include <gtest/gtest.h>

namespace
{

auto transfer(
    std::uint64_t chat,
    std::uint64_t sender,
    std::uint64_t message
)
    -> shd::TransferId
{
    return { shd::ChatId::create(chat).value(), shd::UserId::create(sender).value(),
        shd::MessageId::create(message).value() };
}

TEST(TransferIdTest, EqualityAndOrderingIncludeChatSenderAndMessage)
{
    const auto first { transfer(1, 2, 3) };
    EXPECT_EQ(first, transfer(1, 2, 3));
    EXPECT_LT(first, transfer(2, 1, 1));
    EXPECT_LT(first, transfer(1, 3, 1));
    EXPECT_LT(first, transfer(1, 2, 4));
}

TEST(TransferCancelledTest, PreservesTransferAndOptionalDisconnectFlag)
{
    const auto id { transfer(1, 2, 3) };
    const shd::TransferCancelled ordinary { id, true };
    const shd::TransferCancelled disconnected { id, false, true };

    EXPECT_EQ(ordinary.transfer, id);
    EXPECT_TRUE(ordinary.by_sender);
    EXPECT_FALSE(ordinary.disconnected);
    EXPECT_EQ(disconnected.transfer, id);
    EXPECT_FALSE(disconnected.by_sender);
    EXPECT_TRUE(disconnected.disconnected);
}

} // namespace
