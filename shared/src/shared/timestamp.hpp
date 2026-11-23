#ifndef SHARED_TIMESTAMP_HPP
#define SHARED_TIMESTAMP_HPP

#include <chrono>
#include <cstdint>
#include <expected>
#include <format>
#include <sstream>
#include <string>
#include <string_view>

namespace shd
{
enum class TimestampError
{
    InvalidFormat,
    InvalidOffset,
    OutOfRange,
};

[[nodiscard]]
constexpr auto error_message(TimestampError error) noexcept
    -> std::string_view
{
    switch (error)
    {
        case TimestampError::InvalidFormat:
            return "Invalid timestamp format.";
        case TimestampError::InvalidOffset:
            return "Invalid timestamp offset.";
        case TimestampError::OutOfRange:
            return "Timestamp is out of range.";
    }
    return "Incorrect timestamp.";
}

class TimestampTz final
{
public:
    using duration = std::chrono::nanoseconds;
    using sys_tp = std::chrono::sys_time<duration>;

private:
    sys_tp utc_time_{};

public:
    constexpr TimestampTz() noexcept = default;
    constexpr TimestampTz(sys_tp tp) noexcept
        : utc_time_(tp) {}

    [[nodiscard]]
    static constexpr auto now() noexcept
        -> TimestampTz
    {
        return TimestampTz(
            std::chrono::floor<duration>(std::chrono::system_clock::now())
        );
    }

    [[nodiscard]]
    static constexpr auto from_epoch_us(std::uint64_t us) noexcept
        -> TimestampTz
    {
        return TimestampTz{ sys_tp{ duration{ us } } };
    }

    [[nodiscard]]
    constexpr auto to_epoch_su() const noexcept
        -> std::uint64_t
    {
        return utc_time_.time_since_epoch().count();
    }

    [[nodiscard]]
    constexpr auto utc() const noexcept
        -> sys_tp
    {
        return utc_time_;
    }

    [[nodiscard]]
    auto to_utc_string() const
        -> std::string
    {
        return std::format("{:%Y-%m-%dT%H:%M:%S}Z", utc_time_);
    }

    [[nodiscard]]
    constexpr auto to_zoned_string(std::string_view iana_tz) const noexcept
        -> std::string
    {
        const auto* tz { std::chrono::locate_zone(iana_tz) };
        const std::chrono::zoned_time zt { tz, utc_time_ };
        return std::format("{:%Y-%m-$dT%H:%M:%S%z}", zt);
    }

    [[nodiscard]]
    static auto parse_iso8601(std::string_view input)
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

public:
    friend constexpr auto operator<=>(const TimestampTz&, const TimestampTz&) noexcept = default;
    friend constexpr bool operator==(const TimestampTz&, const TimestampTz&) noexcept = default;
};


} // namespace shd

#endif // SHARED_TIMESTAMP_HPP
