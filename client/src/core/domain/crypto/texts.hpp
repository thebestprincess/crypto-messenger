#ifndef CLIENT_DOMAIN_CRYPTO_TEXTS_HPP
#define CLIENT_DOMAIN_CRYPTO_TEXTS_HPP

#include <cstddef>
#include <format>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace client::domain
{
namespace detail
{

template <typename Tag>
class TextValue final
{
public:
    TextValue(const TextValue&) = default;
    TextValue(TextValue&&) noexcept = default;
    auto operator=(const TextValue&) -> TextValue& = delete;
    auto operator=(TextValue&&) -> TextValue& = delete;

    [[nodiscard]]
    static auto create(std::string value) noexcept
        -> TextValue
    {
        return TextValue(std::move(value));
    }

public:
    [[nodiscard]]
    auto value() const & noexcept
        -> std::string_view
    {
        return value_;
    }
    auto value() const && -> std::string_view = delete;

    [[nodiscard]]
    auto bytes() const & noexcept
        -> std::span<const std::byte>
    {
        return std::as_bytes(std::span(value_.data(), value_.size()));
    }
    auto bytes() const && -> std::span<const std::byte> = delete;

    friend bool operator==(const TextValue&, const TextValue&) noexcept = default;

    friend auto operator<<(
        std::ostream& output,
        const TextValue&
    )
        -> std::ostream&
    {
        return output << "[REDACTED]";
    }

private:
    explicit TextValue(std::string value) noexcept
        : value_(std::move(value))
    {}

    std::string value_;
};

struct PlainTextTag final {};
struct CipherTextTag final {};

} // namespace detail

using PlainText = detail::TextValue<detail::PlainTextTag>;
using CipherText = detail::TextValue<detail::CipherTextTag>;

} // namespace client::domain

template <typename Tag>
struct std::formatter<client::domain::detail::TextValue<Tag>, char>
    : std::formatter<std::string_view, char>
{
    template <typename FormatContext>
    auto format(
        const client::domain::detail::TextValue<Tag>&,
        FormatContext& ctx
    ) const
    {
        return std::formatter<std::string_view, char>::format("[REDACTED]", ctx);
    }
};

#endif // CLIENT_DOMAIN_CRYPTO_TEXTS_HPP
