#include "shared/timestamp.hpp"

#include <gtest/gtest.h>

namespace
{

using shd::TimestampError;
using shd::TimestampTz;

TEST(TimestampTest, EpochAndMicrosecondsRoundTrip)
{
    constexpr std::uint64_t micros { 1'234'567 };
    const auto value { TimestampTz::from_epoch_us(micros) };
    EXPECT_EQ(TimestampTz{}.to_epoch_us(), 0U);
    EXPECT_EQ(value.to_epoch_us(), micros);
    EXPECT_EQ(value.utc().time_since_epoch(), std::chrono::microseconds{micros});
    EXPECT_GT(value, TimestampTz{});
    EXPECT_EQ(value.to_utc_string(), "1970-01-01T00:00:01.234567Z");
}

TEST(TimestampTest, ParsesUtcAndNormalizesExplicitOffset)
{
    const auto utc { TimestampTz::parse_iso8601("2025-01-02T03:04:05.123456Z") };
    ASSERT_TRUE(utc);
    for (const auto input : { "2025-01-02T06:04:05.123456+0300", "2025-01-02T06:04:05.123456+03:00",
                              "2025-01-01T22:04:05.123456-05:00" })
    {
        SCOPED_TRACE(input);
        const auto offset { TimestampTz::parse_iso8601(input) };
        ASSERT_TRUE(offset);
        EXPECT_EQ(*utc, *offset);
        EXPECT_EQ(offset->to_utc_string(), "2025-01-02T03:04:05.123456Z");
    }
}

TEST(TimestampTest, RejectsMalformedDatesAndTrailingInput)
{
    for (const auto malformed : { "", "wrong", "2025-02-29T03:04:05Z", "2025-01-02T03:04:05Z extra",
                                  "2025-01-02T03:04:05+0000 extra", "2025-01-02T03:04:05+00:00 extra" })
    {
        SCOPED_TRACE(malformed);
        const auto result { TimestampTz::parse_iso8601(malformed) };
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error(), TimestampError::InvalidFormat);
    }
}

TEST(TimestampTest, FormatsWithUtcOffsetInIanaZone)
{
    EXPECT_EQ(TimestampTz{}.to_zoned_string("Etc/UTC"), "1970-01-01T00:00:00.000000+0000");
}

} // namespace
