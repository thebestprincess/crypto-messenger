#pragma once

#include "shared/ids.hpp"

#include <pqxx/pqxx>

#include <cstdint>

namespace pqxx
{

template <>
inline constexpr auto name_type<shd::IdType<std::uint64_t, shd::detail::UserIdTag>>() noexcept
    -> std::string_view
{
    return "UserId";
}

template <>
inline constexpr auto name_type<shd::IdType<std::uint64_t, shd::detail::ChatIdTag>>() noexcept
    -> std::string_view
{
    return "ChatId";
}

template <>
inline constexpr auto name_type<shd::IdType<std::uint64_t, shd::detail::MessageIdTag>>() noexcept
    -> std::string_view
{
    return "MessageId";
}

template <>
inline constexpr auto name_type<shd::IdType<std::uint64_t, shd::detail::FriendshipIdTag>>() noexcept
    -> std::string_view
{
    return "FriendshipId";
}

template <
    shd::detail::IdIntegral T,
    shd::detail::IdTag Tag
>
struct nullness<shd::IdType<T, Tag>> : pqxx::no_null<shd::IdType<T, Tag>>
{};

template <
    shd::detail::IdIntegral T,
    shd::detail::IdTag Tag
>
struct string_traits<shd::IdType<T, Tag>>
{
    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        const shd::IdType<T, Tag>& value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<T>::to_buf(buf, value.value(), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        const shd::IdType<T, Tag>& value
    ) noexcept
        -> std::size_t
    {
        return string_traits<T>::size_buffer(value.value());
    }

    [[nodiscard]]
    static auto from_string(
        std::string_view text,
        ctx c = {}
    )
        -> shd::IdType<T, Tag>
    {
        const auto raw { string_traits<T>::from_string(text, c) };
        const auto parsed { shd::IdType<T, Tag>::create(raw) };
        if (!parsed)
        {
            throw pqxx::conversion_error {
                "Invalid non-positive IdType from database",
                c.loc
            };
        }

        return *parsed;
    }
};

} // namespace pqxx
