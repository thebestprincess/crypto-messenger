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
    -> std::expected<TimestampTz, std::string_view>
{
    std::istringstream in { std::string{input} };
    sys_tp tp{};

    in >> std::chrono::parse("%Y-%m-%dT%H:%M:%S%Z", tp);
    if (!in.fail() && in.eof())
    {
        return TimestampTz{ tp };
    }

    in.clear();
    in.seekg(0);
    in >> std::chrono::parse("%Y-%m-%dT%H:%M:%S%z", tp);
    if (!in.fail() && in.eof()) {
        return TimestampTz{tp};
    }

    return std::unexpected(error_message(TimestampError::InvalidFormat));
}
};
