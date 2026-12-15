#pragma once

#include "shared/chat_config.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <optional>
#include <span>

namespace client::domain
{

enum class PaddingError : std::uint8_t { InvalidPadding, OutputTooSmall, EntropyFailure };

namespace detail
{
[[nodiscard]] auto fill_padding_random(std::span<std::byte> bytes) noexcept -> bool;
}

template<std::size_t BlockSize>
[[nodiscard]]
constexpr auto padding_size(
    std::size_t input_size,
    shd::Padding padding
) noexcept
    -> std::size_t
{
    static_assert(BlockSize > 0 && BlockSize <= 255);
    return padding == shd::Padding::None ? 0UZ : BlockSize - input_size % BlockSize;
}

template<std::size_t BlockSize = 8UZ>
[[nodiscard]] constexpr auto add_padding(
    std::span<const std::byte> input,
    std::span<std::byte> output,
    shd::Padding padding
) noexcept
    -> std::expected<std::size_t, PaddingError>
{
    const auto count { padding_size<BlockSize>(input.size(), padding) };
    if (output.size() < input.size() || output.size() - input.size() < count)
    {
        return std::unexpected(PaddingError::OutputTooSmall);
    }
    const auto pad { output.subspan(input.size(), count) };
    if (input.data() != output.data() && !input.empty())
    {
        if consteval
        {
            std::ranges::copy(input, output.begin());
        }
        else
        {
            std::memmove(output.data(), input.data(), input.size());
        }
    }

    switch (padding)
    {
    case shd::Padding::None:
        break;
    case shd::Padding::Zeros:
        std::ranges::fill(pad, std::byte{});
        break;
    case shd::Padding::ANSI_X923:
        std::ranges::fill(pad.first(count - 1), std::byte{});
        pad.back() = static_cast<std::byte>(count);
        break;
    case shd::Padding::PKCS7:
        std::ranges::fill(pad, static_cast<std::byte>(count));
        break;
    case shd::Padding::ISO_10126:
        if (count > 1 && !detail::fill_padding_random(pad.first(count - 1)))
        {
            return std::unexpected(PaddingError::EntropyFailure);
        }
        pad.back() = static_cast<std::byte>(count);
        break;
    default:
        return std::unexpected(PaddingError::InvalidPadding);
    }
    return input.size() + count;
}

template<std::size_t BlockSize = 8UZ>
[[nodiscard]] constexpr auto remove_padding(
    std::span<const std::byte> input,
    shd::Padding padding,
    std::optional<std::size_t> plaintext_size = {}
) noexcept
    -> std::expected<std::span<const std::byte>, PaddingError>
{
    static_assert(BlockSize > 0 && BlockSize <= 255);

    if (plaintext_size.has_value() != (padding == shd::Padding::Zeros))
    {
        return std::unexpected(PaddingError::InvalidPadding);
    }
    if (padding == shd::Padding::None)
    {
        return input;
    }
    if (input.empty() || input.size() % BlockSize != 0)
    {
        return std::unexpected(PaddingError::InvalidPadding);
    }

    if (padding == shd::Padding::Zeros)
    {
        if (*plaintext_size >= input.size() || input.size() - *plaintext_size > BlockSize
            || !std::ranges::all_of(input.subspan(*plaintext_size), [](std::byte byte) { return byte == std::byte{}; }))
        {
            return std::unexpected(PaddingError::InvalidPadding);
        }
        return input.first(*plaintext_size);
    }

    const auto count { std::to_integer<std::size_t>(input.back()) };
    if (count == 0 || count > BlockSize)
    {
        return std::unexpected(PaddingError::InvalidPadding);
    }
    const auto pad { input.last(count) };
    switch (padding)
    {
    case shd::Padding::ANSI_X923:
        if (!std::ranges::all_of(pad.first(count - 1), [](std::byte byte) { return byte == std::byte{}; }))
        {
            return std::unexpected(PaddingError::InvalidPadding);
        }
        break;
    case shd::Padding::PKCS7:
        if (!std::ranges::all_of(pad, [length = input.back()](std::byte byte) { return byte == length; }))
        {
            return std::unexpected(PaddingError::InvalidPadding);
        }
        break;
    case shd::Padding::ISO_10126:
        break;
    default:
        return std::unexpected(PaddingError::InvalidPadding);
    }
    return input.first(input.size() - count);
}

} // namespace client::domain
