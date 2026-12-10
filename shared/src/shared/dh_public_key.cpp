#include "dh_public_key.hpp"

#include <ranges>
#include <utility>
#include <vector>

namespace shd
{

DhPublicKey::DhPublicKey(key_t key)
    : key_(std::move(key))
{}

DhPublicKey::DhPublicKey(key_view key)
    : key_(key | std::ranges::to<std::vector<std::byte>>())
{}

auto DhPublicKey::create(key_t key) noexcept
    -> std::expected<DhPublicKey, DhPublicKeyError>
{
    if (!check_length(key))
    {
        return std::unexpected(DhPublicKeyError::InvalidLength);
    }

    return DhPublicKey(std::move(key));
}

auto DhPublicKey::create(key_view key) noexcept
    -> std::expected<DhPublicKey, DhPublicKeyError>
{
    if (!check_length(key))
    {
        return std::unexpected(DhPublicKeyError::InvalidLength);
    }

    return DhPublicKey(key);
}

auto DhPublicKey::check_length(key_view key) noexcept
    -> bool
{
    return key.size() == key_size;
}

auto DhPublicKey::key() const noexcept
    -> key_view
{
    return key_;
}

} // namespace shd
