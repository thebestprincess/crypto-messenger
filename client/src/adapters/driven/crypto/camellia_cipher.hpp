#ifndef CLIENT_CRYPTO_CAMELLIA_CIPHER_HPP
#define CLIENT_CRYPTO_CAMELLIA_CIPHER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace client::crypto
{

class CamelliaCipher final
{
public:
    static constexpr std::size_t BlockSize { 16UZ };

    CamelliaCipher() = default;
    CamelliaCipher(const CamelliaCipher&) = delete;
    auto operator=(const CamelliaCipher&) -> CamelliaCipher& = delete;
    ~CamelliaCipher();

    void set_key(std::span<const std::byte> key);
    void encrypt(std::span<const std::byte> in_block, std::span<std::byte> out_block) const;
    void decrypt(std::span<const std::byte> in_block, std::span<std::byte> out_block) const;

private:
    void validate_blocks(std::span<const std::byte> in_block, std::span<std::byte> out_block) const;

    std::array<std::uint64_t, 4> whitening_keys_{};
    std::array<std::uint64_t, 24> round_keys_{};
    std::array<std::uint64_t, 6> linear_keys_{};
    std::size_t rounds_{};
};

} // namespace client::crypto

#endif // CLIENT_CRYPTO_CAMELLIA_CIPHER_HPP
