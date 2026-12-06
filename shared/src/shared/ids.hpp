#ifndef SHARED_IDS_HPP
#define SHARED_IDS_HPP

#include <concepts>
#include <cstdint>
#include <expected>
#include <format>
#include <type_traits>

namespace shd
{
namespace detail
{

template <typename T>
concept IdIntegral = std::unsigned_integral<T> &&
                     !std::same_as<std::remove_cv_t<T>, bool>;

template <typename Tag>
concept IdTag = std::is_empty_v<Tag>;

} // namespace shd::detail

enum class IdError
{
    NonPositive
};

template <detail::IdIntegral T, detail::IdTag Tag>
class IdType final
{
    T value_;

    explicit constexpr IdType(T v) noexcept
        : value_(v)
    {}

public:
    using value_type = T;
    using tag_type = Tag;

    [[nodiscard]]
    static constexpr auto create(T val) noexcept
        -> std::expected<IdType, IdError>
    {
        if (val == T{ 0 })
        {
            return std::unexpected(IdError::NonPositive);
        }
        return IdType{ val };
    }

    [[nodiscard]] constexpr auto value() const noexcept -> T { return value_; }

    constexpr auto operator<=>(const IdType&) const noexcept = default;
};

namespace detail
{
struct UserIdTag final {};
struct ChatIdTag final {};
struct MessageIdTag final {};
struct FriendshipIdTag final {};
} // namespace shd::detail

using UserId = IdType<std::uint64_t, detail::UserIdTag>;
using ChatId = IdType<std::uint64_t, detail::ChatIdTag>;
using MessageId = IdType<std::uint64_t, detail::MessageIdTag>;
using FriendshipId = IdType<std::uint64_t, detail::FriendshipIdTag>;

} // namespace shd

template <shd::detail::IdIntegral T, typename Tag, typename CharT>
struct std::formatter<shd::IdType<T, Tag>, CharT> : std::formatter<T, CharT>
{
    template <typename FormatContext>
    auto format(
        const shd::IdType<T, Tag>& id,
        FormatContext& ctx
    ) const
    {
        return std::formatter<T, CharT>::format(id.value(), ctx);
    }
};

template <shd::detail::IdIntegral T, typename Tag>
struct std::hash<shd::IdType<T, Tag>>
{
    [[nodiscard]]
    auto operator()(const shd::IdType<T, Tag>& id) const noexcept
        -> std::size_t
    {
        return std::hash<T>{}(id.value());
    }
};

#endif // SHARED_IDS_HPP
