#ifndef SHARED_IDS_HPP
#define SHARED_IDS_HPP

#include <cstdint>
#include <format>
#include <type_traits>
#include <utility>

namespace shd
{

template <typename T, typename Tag>
struct StrongType
{
    T value;

    using value_type = T;
    using tag_type = Tag;

    explicit constexpr StrongType(const T& v) noexcept(std::is_nothrow_copy_constructible_v<T>)
        : value(v) {}
    explicit constexpr StrongType(T&& v) noexcept(std::is_nothrow_move_constructible_v<T>)
        : value(std::move(v)) {}

    constexpr auto operator<=>(const StrongType&) const = default;
};

using UserId = StrongType<std::uint64_t, struct UserIdTag>;
using ChatId = StrongType<std::uint64_t, struct ChatIdTag>;
using MessageId = StrongType<std::uint64_t, struct MessageIdTag>;

} // namespace shd

template <typename T, typename Tag, typename CharT>
struct std::formatter<shd::StrongType<T, Tag>, CharT> : std::formatter<T, CharT>
{
    template <typename FormatContext>
    auto format(
        const shd::StrongType<T, Tag>& id,
        FormatContext& ctx
    ) const
    {
        return std::formatter<T, CharT>::format(id.value, ctx);
    }
};

template <typename T, typename Tag>
struct std::hash<shd::StrongType<T, Tag>>
{
    std::size_t operator()(const shd::StrongType<T, Tag>& id) const noexcept
    {
        return std::hash<T>{}(id.value);
    }
};

#endif // SHARED_IDS_HPP
