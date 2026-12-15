#ifndef SHARED_CHAT_CONFIG_HPP
#define SHARED_CHAT_CONFIG_HPP

#include <magic_enum/magic_enum.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <format>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

namespace shd
{
enum class Algorithm : std::uint8_t
{
    Camellia128,
    Camellia192,
    Camellia256,
    RC5_32_12_16,
    RC5_32_20_16,
    RC5_64_20_32,
};
enum class Mode : std::uint8_t { ECB, CBC, PCBC, OFB, CFB, CTR, RandomDelta };
enum class Padding : std::uint8_t { None, Zeros, ANSI_X923, PKCS7, ISO_10126 };

enum class ConfigError : std::uint8_t
{
    ModeWithoutPadding,
    InvalidAlgorithm,
    InvalidMode
};

[[nodiscard]]
constexpr bool mode_allows_padding(Mode mode) noexcept
{
    switch (mode)
    {
        case Mode::OFB:
        case Mode::CFB:
        case Mode::CTR:
        case Mode::RandomDelta:
            return false;
        case Mode::ECB:
        case Mode::CBC:
        case Mode::PCBC:
            return true;
    }
    return false;
}

[[nodiscard]]
constexpr auto allowed_paddings(Mode mode) noexcept
    -> std::span<const Padding>
{
    static constexpr std::array<Padding, 1> none_only { Padding::None };
    static constexpr std::array<Padding, 4> all_paddings
    {
        Padding::Zeros,
        Padding::ANSI_X923,
        Padding::PKCS7,
        Padding::ISO_10126
    };

    return mode_allows_padding(mode)
        ? std::span<const Padding> { all_paddings }
        : std::span<const Padding> { none_only };
}

[[nodiscard]]
constexpr auto error_message(ConfigError err) noexcept
    -> std::string_view
{
    switch (err)
    {
        case ConfigError::ModeWithoutPadding:
            return "The selected padding is incompatible with the encryption mode.";
        case ConfigError::InvalidAlgorithm:
            return "Unknown encryption algorithm.";
        case ConfigError::InvalidMode:
            return "Unknown encryption mode.";
    }
    return "Incorrect configuration.";
}

[[nodiscard]]
constexpr auto get_block_size_bytes(Algorithm algo) noexcept
    -> std::size_t
{
    switch (algo)
    {
        case Algorithm::Camellia128:
        case Algorithm::Camellia192:
        case Algorithm::Camellia256:
        case Algorithm::RC5_64_20_32:
            return 16UZ;
        case Algorithm::RC5_32_12_16:
        case Algorithm::RC5_32_20_16:
            return 8UZ;
    }

    std::unreachable();
}

[[nodiscard]]
constexpr auto get_iv_size_bytes(
    Algorithm algo,
    Mode mode
) noexcept
    -> std::size_t
{
    if (mode == Mode::ECB)
    {
        return 0UZ;
    }
    const auto block_size { get_block_size_bytes(algo) };
    return mode == Mode::RandomDelta ? block_size + block_size / 2 : block_size;
}

[[nodiscard]]
constexpr auto get_key_size_bytes(Algorithm algo)
    -> std::size_t
{
    switch (algo)
    {
        case Algorithm::Camellia128:
        case Algorithm::RC5_32_12_16:
        case Algorithm::RC5_32_20_16:
            return 16UZ;
        case Algorithm::Camellia192:
            return 24UZ;
        case Algorithm::Camellia256:
        case Algorithm::RC5_64_20_32:
            return 32UZ;
    }
    std::unreachable();
}

class ChatConfig final
{
    Algorithm algo_ { Algorithm::Camellia128 };
    Mode mode_ { Mode::CBC };
    Padding pad_ { Padding::PKCS7 };

    explicit constexpr ChatConfig(
        Algorithm algo,
        Mode mode,
        Padding pad
    ) noexcept
        : algo_(algo)
        , mode_(mode)
        , pad_(pad)
    {}

public:
    constexpr ChatConfig() noexcept = default;
    constexpr ChatConfig(const ChatConfig&) noexcept = default;
    constexpr ChatConfig& operator=(const ChatConfig&) noexcept = default;
    constexpr ChatConfig(ChatConfig&&) noexcept = default;
    constexpr ChatConfig& operator=(ChatConfig&&) noexcept = default;

    [[nodiscard]]
    static constexpr auto create(
        Algorithm algo,
        Mode mode,
        Padding pad
    ) noexcept
        -> std::expected<ChatConfig, ConfigError>
    {
        if (!magic_enum::enum_contains(algo))
        {
            return std::unexpected(ConfigError::InvalidAlgorithm);
        }
        if (!magic_enum::enum_contains(mode))
        {
            return std::unexpected(ConfigError::InvalidMode);
        }
        if (!is_padding_allowed(mode, pad))
        {
            return std::unexpected(ConfigError::ModeWithoutPadding);
        }
        return ChatConfig(algo, mode, pad);
    }

    [[nodiscard]] constexpr auto algorithm() const noexcept -> Algorithm { return algo_; }
    [[nodiscard]] constexpr auto mode() const noexcept -> Mode { return mode_; }
    [[nodiscard]] constexpr auto pad() const noexcept -> Padding { return pad_; }

    [[nodiscard]]
    friend constexpr bool operator==(
        const ChatConfig&,
        const ChatConfig&
    ) noexcept = default;

private:
    [[nodiscard]]
    static constexpr bool is_padding_allowed(
        Mode mode,
        Padding pad
    ) noexcept
    {
        std::span<const Padding> allowed = allowed_paddings(mode);
        return std::ranges::contains(allowed, pad);
    }
};

[[nodiscard]]
constexpr auto mode_to_sv(Mode mode) noexcept
    -> std::string_view
{
    switch (mode)
    {
        case Mode::ECB: return "ecb";
        case Mode::CBC: return "cbc";
        case Mode::PCBC: return "pcbc";
        case Mode::OFB: return "ofb";
        case Mode::CFB: return "cfb";
        case Mode::CTR: return "ctr";
        case Mode::RandomDelta: return "random_delta";
    }
    std::unreachable();
}

[[nodiscard]]
constexpr auto padding_to_sv(Padding pad) noexcept
    -> std::string_view
{
    switch (pad)
    {
        case Padding::None: return "none";
        case Padding::Zeros: return "zeros";
        case Padding::PKCS7: return "pkcs7";
        case Padding::ANSI_X923: return "ansi_x923";
        case Padding::ISO_10126: return "iso_10126";
    }
    std::unreachable();
}

[[nodiscard]]
constexpr auto algorithm_to_sv(Algorithm algo) noexcept
    -> std::string_view
{
    switch (algo)
    {
        case Algorithm::Camellia128: return "camellia128";
        case Algorithm::Camellia192: return "camellia192";
        case Algorithm::Camellia256: return "camellia256";
        case Algorithm::RC5_32_12_16: return "rc5_32_12_16";
        case Algorithm::RC5_32_20_16: return "rc5_32_20_16";
        case Algorithm::RC5_64_20_32: return "rc5_64_20_32";
    }
    std::unreachable();
}

[[nodiscard]]
constexpr auto mode_from_string(std::string_view mode) noexcept
    -> std::optional<Mode>
{
    if (std::ranges::equal(mode, mode_to_sv(Mode::RandomDelta), magic_enum::case_insensitive))
    {
        return Mode::RandomDelta;
    }
    return magic_enum::enum_cast<Mode>(mode, magic_enum::case_insensitive);
}

[[nodiscard]]
constexpr auto algorithm_from_string(std::string_view algo) noexcept
    -> std::optional<Algorithm>
{
    return magic_enum::enum_cast<Algorithm>(algo, magic_enum::case_insensitive);
}

[[nodiscard]]
constexpr auto padding_from_string(std::string_view pad) noexcept
    -> std::optional<Padding>
{
    return magic_enum::enum_cast<Padding>(pad, magic_enum::case_insensitive);
}

} // namespace shd

template<>
struct std::formatter<shd::ChatConfig> : std::formatter<std::string_view>
{
    auto format(
        const shd::ChatConfig& cfg,
        std::format_context& ctx
    ) const
    {
        return std::format_to(
            ctx.out(),
            "Algorithm: {}, mode: {}, padding: {}",
            shd::algorithm_to_sv(cfg.algorithm()),
            shd::mode_to_sv(cfg.mode()),
            shd::padding_to_sv(cfg.pad())
        );
    }
};

#endif // SHARED_CHAT_CONFIG_HPP
