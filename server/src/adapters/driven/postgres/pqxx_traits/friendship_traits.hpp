#pragma once

#include "core/domain/friendship/friendship.hpp"

#include <pqxx/pqxx>
#include <string_view>

namespace pqxx
{
template<>
inline constexpr auto name_type<server::domain::Friendship::Status>() noexcept
    -> std::string_view
{
    return "Friendship status";
}

template <>
struct nullness<server::domain::Friendship::Status> : pqxx::no_null<server::domain::Friendship::Status>
{};

template <>
struct string_traits<server::domain::Friendship::Status>
{
    static constexpr auto to_sv(server::domain::Friendship::Status s) -> std::string_view
    {
        return server::domain::Friendship::status_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        server::domain::Friendship::Status value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        server::domain::Friendship::Status value
    ) noexcept
        -> std::size_t
    {
        return string_traits<std::string_view>::size_buffer(to_sv(value));
    }

    [[nodiscard]]
    static auto from_string(
        std::string_view text,
        ctx c = {}
    )
        -> server::domain::Friendship::Status
    {
        auto parse { server::domain::Friendship::status_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown Friendship::Status: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};

} // namespace pqxx
