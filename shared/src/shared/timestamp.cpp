#include "timestamp.hpp"

#include <format>
#include <sstream>

namespace shd
{
auto TimestampTz::to_utc_string() const
    -> std::string
{
    return std::format("{:%Y-%m-%dT%H:%M:%S}Z", utc_time_);
}

auto TimestampTz::to_zoned_string(std::string_view iana_tz) const
    -> std::string
{
    const auto* tz { std::chrono::locate_zone(iana_tz) };
    const std::chrono::zoned_time zt { tz, utc_time_ };
    return std::format("{:%Y-%m-%dT%H:%M:%S%z}", zt);
}

auto TimestampTz::parse_iso8601(std::string_view input)
    -> std::expected<TimestampTz, TimestampError>
{
    for (const auto* format : { "%Y-%m-%dT%H:%M:%SZ", "%Y-%m-%dT%H:%M:%S%z", "%Y-%m-%dT%H:%M:%S%Ez" })
    {
        std::istringstream in { std::string{input} };
        sys_tp tp {};
        in >> std::chrono::parse(format, tp);
        if (!in.fail() && in.peek() == std::char_traits<char>::eof())
        {
            return TimestampTz{ tp };
        }
    }

    return std::unexpected(TimestampError::InvalidFormat);
}

}; // namespace shd
