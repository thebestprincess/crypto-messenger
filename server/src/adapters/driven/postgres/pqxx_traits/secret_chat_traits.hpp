#pragma once

#include "core/domain/secret_chat/secret_chat.hpp"
#include "core/domain/secret_chat/secret_chat_member.hpp"

#include <pqxx/pqxx>

#include <string_view>

namespace pqxx
{

template<>
inline constexpr auto name_type<server::domain::SecretChat::State>() noexcept
    -> std::string_view
{
    return "SecretChat state";
}

template <>
struct nullness<server::domain::SecretChat::State> : pqxx::no_null<server::domain::SecretChat::State>
{};

template <>
struct string_traits<server::domain::SecretChat::State>
{
    static constexpr auto to_sv(server::domain::SecretChat::State s) -> std::string_view
    {
        return server::domain::SecretChat::state_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        server::domain::SecretChat::State value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        server::domain::SecretChat::State value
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
        -> server::domain::SecretChat::State
    {
        auto parse { server::domain::SecretChat::state_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown SecretChat::Status: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};

template<>
inline constexpr auto name_type<server::domain::SecretChatMember::Role>() noexcept
    -> std::string_view
{
    return "SecretChatMember role";
}

template <>
struct nullness<server::domain::SecretChatMember::Role> : pqxx::no_null<server::domain::SecretChatMember::Role>
{};

template <>
struct string_traits<server::domain::SecretChatMember::Role>
{
    static constexpr auto to_sv(server::domain::SecretChatMember::Role s) -> std::string_view
    {
        return server::domain::SecretChatMember::role_to_sv(s);
    }

    [[nodiscard]]
    static auto to_buf(
        std::span<char> buf,
        server::domain::SecretChatMember::Role value,
        ctx c = {}
    )
        -> std::string_view
    {
        return string_traits<std::string_view>::to_buf(buf, to_sv(value), c);
    }

    [[nodiscard]]
    static auto size_buffer(
        server::domain::SecretChatMember::Role value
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
        -> server::domain::SecretChatMember::Role
    {
        auto parse { server::domain::SecretChatMember::role_from_string(text) };
        if (!parse)
        {
            throw pqxx::conversion_error {
                std::format("Unknown SecretChatMember::Role: '{}'", text),
                c.loc
            };
        }

        return *parse;
    }
};

} // namespace pqxx
