#ifndef SHARED_DH_PUBLIC_KEY_HPP
#define SHARED_DH_PUBLIC_KEY_HPP

#include <expected>
#include <vector>
#include <span>

namespace shd
{

enum class DhPublicKeyError
{
    InvalidLength,
};

class DhPublicKey final
{
public:
    static constexpr std::size_t key_size { 256UZ };
    using key_t = std::vector<std::byte>;
    using key_view = std::span<const std::byte>;

private:
    key_t key_;

    explicit DhPublicKey(key_t key);
    explicit DhPublicKey(key_view key);

public:
    [[nodiscard]] static auto create(key_t key) noexcept
        -> std::expected<DhPublicKey, DhPublicKeyError>;
    [[nodiscard]] static auto create(key_view key) noexcept
        -> std::expected<DhPublicKey, DhPublicKeyError>;
public:
    [[nodiscard]] auto key() const noexcept -> key_view;

private:
    [[nodiscard]] static auto check_length(key_view key) noexcept -> bool;
};

} // namespace shd::dh

#endif // SHARED_DH_PUBLIC_KEY_HPP
