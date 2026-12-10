#pragma once

#include "shared/chat_config.hpp"

#include <pqxx/pqxx>

#include <string_view>

namespace pqxx
{

template<>
inline constexpr auto name_type<shd::Algorithm>() noexcept
    -> std::string_view
{
    return "Cipher algorithm";
}

template <>
struct nullness<shd::Algorithm> : pqxx::no_null<shd::Algorithm>
{};

template <>
struct string_traits<shd::Algorithm>
{
    static constexpr auto to_sv(shd::Algorithm s) -> std::string_view
    {
        return shd::algorithm_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        shd::Algorithm value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        shd::Algorithm value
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
        -> shd::Algorithm
    {
        auto parse { shd::algorithm_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown Cipher algorithm: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};


template<>
inline constexpr auto name_type<shd::Mode>() noexcept
    -> std::string_view
{
    return "Cipher mode";
}

template <>
struct nullness<shd::Mode> : pqxx::no_null<shd::Mode>
{};

template <>
struct string_traits<shd::Mode>
{
    static constexpr auto to_sv(shd::Mode s) -> std::string_view
    {
        return shd::mode_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        shd::Mode value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        shd::Mode value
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
        -> shd::Mode
    {
        auto parse { shd::mode_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown cipher mode: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};


template<>
inline constexpr auto name_type<shd::Padding>() noexcept
    -> std::string_view
{
    return "Cipher padding role";
}

template <>
struct nullness<shd::Padding> : pqxx::no_null<shd::Padding>
{};

template <>
struct string_traits<shd::Padding>
{
    static constexpr auto to_sv(shd::Padding s) -> std::string_view
    {
        return shd::padding_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        shd::Padding value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        shd::Padding value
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
        -> shd::Padding
    {
        auto parse { shd::padding_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown cipher padding: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};
} // namespace pqxx
