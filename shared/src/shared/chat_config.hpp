#ifndef SHARED_CHAT_CONFIG_HPP
#define SHARED_CHAT_CONFIG_HPP

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <format>
#include <span>
#include <string>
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
enum class Mode : std::uint8_t { ECB, CBC, PCBC, OFB, CFB, CTR };
enum class Padding : std::uint8_t { None, Zeros, ANSI_X923, PKCS7, ISO_10126 };

enum class ConfigError : std::uint8_t
{
    ModeWithoutPadding
};

[[nodiscard]]
constexpr bool mode_allows_padding(Mode mode) noexcept
{
    switch (mode)
    {
        case Mode::OFB:
        case Mode::CFB:
        case Mode::CTR:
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
            return "The selected encryption mode does not use padding (None required).";
    }
    return "Incorrect configuration.";
}

[[nodiscard]]
constexpr auto get_iv_size(
    Algorithm algo,
    Mode mode
) noexcept
    -> std::size_t
{
    if (mode == Mode::ECB)
    {
        return 0UZ;
    }

    switch (algo)
    {
        case Algorithm::Camellia128:
        case Algorithm::Camellia192:
        case Algorithm::Camellia256:
        case Algorithm::RC5_64_20_32:
            return 128UZ;
        case Algorithm::RC5_32_12_16:
        case Algorithm::RC5_32_20_16:
            return 64UZ;
    }

    std::unreachable();
}

class ChatConfig final
{
    Algorithm algo_ { Algorithm::Camellia128 };
    Mode mode_ { Mode::CBC };
    Padding pad_ { Padding::PKCS7 };
    std::size_t iv_size_ { 128UZ };

    explicit constexpr ChatConfig(
        Algorithm algo,
        Mode mode,
        Padding pad,
        std::size_t iv_size
    ) noexcept
        : algo_(algo)
        , mode_(mode)
        , pad_(pad)
        , iv_size_(iv_size)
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
        -> std::expected<ChatConfig, std::string_view>
    {
        if (!is_padding_allowed(mode, pad))
        {
            return std::unexpected(error_message(ConfigError::ModeWithoutPadding));
        }
        return ChatConfig(algo, mode, pad, get_iv_size(algo, mode));
    }

    [[nodiscard]] constexpr auto algorithm() const noexcept -> Algorithm { return algo_; }
    [[nodiscard]] constexpr auto mode() const noexcept -> Mode { return mode_; }
    [[nodiscard]] constexpr auto pad() const noexcept -> Padding { return pad_; }
    [[nodiscard]] constexpr auto iv_size() const noexcept -> std::size_t { return iv_size_; }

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
constexpr auto to_string(Mode mode) noexcept
    -> std::string_view
{
    switch (mode)
    {
        case Mode::ECB: return "ECB";
        case Mode::CBC: return "CBC";
        case Mode::PCBC: return "PCBC";
        case Mode::OFB: return "OFB";
        case Mode::CFB: return "CFB";
        case Mode::CTR: return "CTR";
    }
    return "Unknown";
}

[[nodiscard]]
constexpr auto to_string(Padding pad) noexcept
    -> std::string_view
{
    switch (pad)
    {
        case Padding::None: return "None";
        case Padding::Zeros: return "Zeros";
        case Padding::ANSI_X923: return "ANSI_X923";
        case Padding::PKCS7: return "PKCS7";
        case Padding::ISO_10126: return "ISO_10126";
    }
    return "Unknown";
}

[[nodiscard]]
constexpr auto to_string(Algorithm algo) noexcept
    -> std::string_view
{
    switch (algo)
    {
        case Algorithm::Camellia128: return "Camellia128";
        case Algorithm::Camellia192: return "Camellia192";
        case Algorithm::Camellia256: return "Camellia256";
        case Algorithm::RC5_32_12_16: return "RC5_32_12_16";
        case Algorithm::RC5_32_20_16: return "RC5_32_20_16";
        case Algorithm::RC5_64_20_32: return "RC5_64_20_32";
    }
    return "Unknown";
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
            "Algorithm: {}, mode: {}, padding: {}, iv_size: {}",
            shd::to_string(cfg.algorithm()),
            shd::to_string(cfg.mode()),
            shd::to_string(cfg.pad()),
            std::to_string(cfg.iv_size())
        );
}
};

#endif // SHARED_CHAT_CONFIG_HPP
