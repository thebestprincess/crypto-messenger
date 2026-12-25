#include "core/domain/chat/local_message.hpp"
#include "core/support/fixtures.hpp"
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

using domain::LocalMessage;
using domain::LocalMessageError;
using Direction = LocalMessage::Direction;

TEST(LocalMessageTest, PreservesFilePathAndOutgoingDirection)
{
    const std::filesystem::path path { "received/sample.txt" };
    const auto time { shd::TimestampTz::from_epoch_us(123456) };
    const auto message { LocalMessage::create(message_id, sender_id, chat_id, time, path, Direction::Outgoing) };

    ASSERT_TRUE(message);
    EXPECT_EQ(message->id(), message_id);
    EXPECT_EQ(message->sender(), sender_id);
    EXPECT_EQ(message->chat(), chat_id);
    EXPECT_EQ(message->sent_at(), time);
    EXPECT_EQ(message->direction(), Direction::Outgoing);
    EXPECT_EQ(message->payload_type(), LocalMessage::PayloadType::File);
    EXPECT_THAT(message->payload(), testing::VariantWith<std::filesystem::path>(path));
}

TEST(LocalMessageTest, RejectsEmptyPayloadInvalidDirectionAndInvalidTimes)
{
    const auto create = [](shd::TimestampTz time, LocalMessage::Payload payload, Direction direction)
    {
        return LocalMessage::create(message_id, sender_id, chat_id, time, std::move(payload), direction);
    };
    const auto empty_text { create({}, std::string{}, Direction::Incoming) };
    const auto empty_path { create({}, std::filesystem::path{}, Direction::Incoming) };
    const auto invalid_direction { create({}, std::string{"text"}, static_cast<Direction>(0)) };
    const auto future { create(shd::TimestampTz{shd::TimestampTz::now().utc() + std::chrono::hours{1}},
                               std::string{"text"}, Direction::Incoming) };
    const auto before_epoch { create(shd::TimestampTz{shd::TimestampTz::sys_tp{std::chrono::microseconds{-1}}},
                                     std::string{"text"}, Direction::Incoming) };
    ASSERT_FALSE(empty_text);
    ASSERT_FALSE(empty_path);
    ASSERT_FALSE(invalid_direction);
    ASSERT_FALSE(future);
    ASSERT_FALSE(before_epoch);
    EXPECT_EQ(empty_text.error(), LocalMessageError::EmptyText);
    EXPECT_EQ(empty_path.error(), LocalMessageError::InvalidFilePath);
    EXPECT_EQ(invalid_direction.error(), LocalMessageError::InvalidDirection);
    EXPECT_EQ(future.error(), LocalMessageError::FutureTimestamp);
    EXPECT_EQ(before_epoch.error(), LocalMessageError::InvalidTimestamp);
}

} // namespace
} // namespace client::test
