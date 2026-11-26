#ifndef SHARED_IV_HPP
#define SHARED_IV_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <vector>

namespace shd
{
enum class IvError : std::uint8_t
{
    ZeroLength,
    TooLarge,
    SizeMismatch,
    EntropyFailure
};

[[nodiscard]]
constexpr auto error_message(IvError err) noexcept
    -> std::string_view
{
    switch (err)
    {
        case IvError::ZeroLength:
            return "IV length must be greater than 0.";
        case IvError::TooLarge:
            return "IV length is too large.";
        case IvError::SizeMismatch:
            return "IV length doesn't match the specified size.";
        case IvError::EntropyFailure:
            return "IV generation failure";
    }
    return "Incorrect IV.";
}

class InitializationVector final
{
public:
    static constexpr std::size_t max_bytes { 32UZ };

private:
    using Buffer = std::array<std::byte, max_bytes>;

    Buffer data_{};
    std::size_t size_{};

    explicit constexpr InitializationVector(
        const Buffer& buf,
        std::size_t size
    ) noexcept
        : data_(buf)
        , size_(size)
    {}

    [[nodiscard]]
    static constexpr auto validate_length(std::size_t length) noexcept
        -> std::expected<void, IvError>
    {
        if (length == 0)
        {
            return std::unexpected(IvError::ZeroLength);
        }
        if (length > max_bytes)
        {
            return std::unexpected(IvError::TooLarge);
        }
        return {};
    }

    [[nodiscard]]
    static bool fill_csprng(std::span<std::byte> out) noexcept;

public:
    InitializationVector() = delete;

    constexpr InitializationVector(const InitializationVector&) noexcept = default;
    constexpr InitializationVector& operator=(const InitializationVector&) noexcept = default;
    constexpr InitializationVector(InitializationVector&&) noexcept = default;
    constexpr InitializationVector& operator=(InitializationVector&&) noexcept = default;
    constexpr ~InitializationVector() noexcept = default;

    [[nodiscard]]
    static auto generate(std::size_t length) noexcept
        -> std::expected<InitializationVector, std::string_view>;

    [[nodiscard]]
    static constexpr auto from_bytes(
        std::span<const std::byte> bytes,
        std::size_t expected_length
    ) noexcept
        -> std::expected<InitializationVector, std::string_view>
    {
        if (auto check = validate_length(expected_length); !check)
        {
            return std::unexpected(error_message(check.error()));
        }
        if (bytes.size() != expected_length)
        {
            return std::unexpected(error_message(IvError::SizeMismatch));
        }

        Buffer buf{};
        std::ranges::copy(bytes, buf.begin());
        return InitializationVector(buf, expected_length);
    }

    [[nodiscard]]
    constexpr auto bytes() const noexcept
        -> std::span<const std::byte>
    {
        return { data_.data(), size_ };
    }

    [[nodiscard]]
    constexpr auto size() const noexcept
        -> std::size_t
    {
        return size_;
    }

    [[nodiscard]]
    constexpr auto to_vector() const
        -> std::vector<std::byte>
    {
        return std::vector<std::byte>{ data_.begin(), data_.begin() + size_ };
    }

    [[nodiscard]]
    friend constexpr bool operator==(
        const InitializationVector& lhs,
        const InitializationVector& rhs
    ) noexcept
    {
        return lhs.size_ == rhs.size_ &&
               std::equal(
                   lhs.data_.begin(),
                   lhs.data_.begin() + lhs.size_,
                   rhs.data_.begin()
               );
    }
};

} // namespace shd

#endif // SHARED_IV_HPP
