#pragma once

#include "shared/dh_public_key.hpp"

#include <pqxx/pqxx>

#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <span>

namespace pqxx
{
template<>
inline constexpr auto name_type<shd::DhPublicKey>() noexcept
    -> std::string_view
{
    return "Diffie-Hellman public key";
}

template <>
struct nullness<shd::DhPublicKey> : pqxx::no_null<shd::DhPublicKey>
{};

template <>
struct string_traits<shd::DhPublicKey>
{
    using inner = string_traits<bytes_view>;

    static std::size_t size_buffer(const shd::DhPublicKey& value) noexcept
    {
        return inner::size_buffer(value.key());
    }

    static std::string_view to_buf(
        std::span<char> buf,
        const shd::DhPublicKey& value,
        conversion_context ctx = {})
    {
        return inner::to_buf(buf, value.key(), ctx);
    }

    static auto from_string(
        std::string_view text,
        conversion_context ctx = {}
    )
        -> shd::DhPublicKey
    {
        const auto raw { string_traits<bytes>::from_string(text, ctx) };
        auto key_res { shd::DhPublicKey::create(std::move(raw)) };
        if (!key_res)
        {
            throw std::invalid_argument("DhPublicKey traits: raw data is corrupted.");
        }
        return std::move(*key_res);
    }
};

} // namespace pqxx
