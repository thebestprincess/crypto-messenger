#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace shd::config
{

inline auto read(const std::filesystem::path& path)
    -> nlohmann::json
{
    std::ifstream input { path };
    if (!input) throw std::invalid_argument("Cannot open config: " + path.string());

    auto value(nlohmann::json::parse(input, nullptr, false));
    if (!value.is_object())
    {
        throw std::invalid_argument("Config must contain a valid JSON object: " + path.string());
    }

    return value;
}

inline auto text(
    const nlohmann::json& object,
    std::string_view key,
    std::string fallback
)
    -> std::string
{
    const auto item { object.find(key) };
    if (item == object.end()) return fallback;
    if (item->is_string())
    {
        auto result { item->get<std::string>() };
        if (!result.empty() && !result.contains('\0')) return result;
    }
    throw std::invalid_argument(std::string{key} + " must be a nonempty string");
}

inline auto integer(
    const nlohmann::json& object,
    std::string_view key,
    std::uint64_t fallback,
    std::uint64_t minimum,
    std::uint64_t maximum
)
    -> std::uint64_t
{
    const auto item { object.find(key) };
    if (item == object.end()) return fallback;
    if (item->is_number_unsigned() || (item->is_number_integer() && item->get<std::int64_t>() >= 0))
    {
        const auto result { item->get<std::uint64_t>() };
        if (result >= minimum && result <= maximum) return result;
    }
    throw std::invalid_argument(std::string{key} + " must be an integer in [" + std::to_string(minimum)
        + ", " + std::to_string(maximum) + "]");
}

} // namespace shd::config
