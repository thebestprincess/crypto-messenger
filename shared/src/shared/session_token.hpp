#ifndef SHARED_SESSION_TOKEN_HPP
#define SHARED_SESSION_TOKEN_HPP

#include <concepts>
#include <format>
#include <ostream>
#include <type_traits>
#include <utility>
#include <string>
#include <string_view>

namespace shd
{

template <typename T>
concept EqualityComparable = requires(const T& a, const T& b) {
    { a == b } -> std::convertible_to<bool>;
};

template <typename T, typename Tag>
class SecretType final
{
    T value_;

public:
    using value_type = T;
    using tag_type = Tag;

    explicit constexpr SecretType(const T& v) noexcept(std::is_nothrow_copy_constructible_v<T>)
        : value_(v) {}
    explicit constexpr SecretType(T&& v) noexcept(std::is_nothrow_move_constructible_v<T>)
        : value_(std::move(v)) {}

    SecretType(const SecretType&) = delete;
    SecretType& operator=(const SecretType&) = delete;

    SecretType(SecretType&&) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
    SecretType& operator=(SecretType&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;

public:

    // UNSAFE
    [[nodiscard]]
    constexpr const T& expose() const noexcept
    {
        return value_;
    }

    friend constexpr bool operator==(
        const SecretType& lhs,
        const SecretType& rhs
    ) noexcept
        requires EqualityComparable<T>
    {
        return lhs.value_ == rhs.value_;
    }
};

template <typename T, typename Tag>
std::ostream& operator<<(
    std::ostream& os,
    const SecretType<T, Tag>&
)
{
    return os << "[REDACTED]";
}

using SessionToken = SecretType<std::string, struct SessionTokenTag>;

} // namespace shd

template <typename T, typename Tag, typename CharT>
struct std::formatter<shd::SecretType<T, Tag>, CharT> : std::formatter<std::string_view, CharT>
{
    template <typename FormatContext>
    auto format(
        const shd::SecretType<T, Tag>&,
        FormatContext& ctx
    ) const
    {
        return std::formatter<std::string_view, CharT>::format("[REDACTED]", ctx);
    }
};

#endif // SHARED_SESSION_TOKEN_HPP
