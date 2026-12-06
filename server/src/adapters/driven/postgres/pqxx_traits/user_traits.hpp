#pragma once

#include "core/domain/user/login.hpp"
#include "core/domain/user/password_hash.hpp"
#include "core/domain/user/user.hpp"

#include <pqxx/pqxx>

namespace pqxx
{

template<>
inline constexpr auto name_type<server::domain::User::Status>() noexcept
    -> std::string_view
{
    return "User status";
}

template <>
struct nullness<server::domain::User::Status> : pqxx::no_null<server::domain::User::Status>
{};

template <>
struct string_traits<server::domain::User::Status>
{
    static constexpr auto to_sv(server::domain::User::Status s)
        -> std::string_view
    {
        return server::domain::User::status_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        server::domain::User::Status value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        server::domain::User::Status value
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
        -> server::domain::User::Status
    {
        auto parse { server::domain::User::status_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown User::Status: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};



template<>
inline constexpr auto name_type<server::domain::Login>() noexcept
    -> std::string_view
{
    return "Login";
}

template <>
struct nullness<server::domain::Login> : pqxx::no_null<server::domain::Login>
{};

template <>
struct string_traits<server::domain::Login>
{
    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        const server::domain::Login& value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, value.login(), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        const server::domain::Login& value
    ) noexcept
        -> std::size_t
    {
        return string_traits<std::string_view>::size_buffer(value.login());
    }

    [[nodiscard]]
    static auto from_string(
        std::string_view text,
        ctx c = {}
    )
        -> server::domain::Login
    {
        auto parsed { server::domain::Login::create(text) };
        if (!parsed)
        {
            throw pqxx::conversion_error {
                std::format("Invalid Login value from database: '{}'", text),
                c.loc
            };
        }

        return std::move(*parsed);
    }
};



template<>
inline constexpr auto name_type<server::domain::PasswordHash>() noexcept
    -> std::string_view
{
    return "PasswordHash";
}

template <>
struct nullness<server::domain::PasswordHash> : pqxx::no_null<server::domain::PasswordHash>
{};

template <>
struct string_traits<server::domain::PasswordHash>
{
    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        const server::domain::PasswordHash& value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, value.hash_sv(), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        const server::domain::PasswordHash& value
    ) noexcept
        -> std::size_t
    {
        return string_traits<std::string_view>::size_buffer(value.hash_sv());
    }

    [[nodiscard]]
    static auto from_string(
        std::string_view text,
        ctx c = {}
    )
        -> server::domain::PasswordHash
    {
        auto parsed { server::domain::PasswordHash::restore(text) };
        if (!parsed)
        {
            throw pqxx::conversion_error {
                "Invalid PasswordHash value from database",
                c.loc
            };
        }

        return std::move(*parsed);
    }
};

} // namespace pqxx
