#ifndef CLIENT_CRYPTO_RC5_CIPHER_HPP
#define CLIENT_CRYPTO_RC5_CIPHER_HPP

/*
 * In RC5:
 * Control block (v: 1byte, w: 1byte, r: 1byte, b: 1byte, S: b bytes => b bytes + 4bytes)
 * v = Version number 0x10 for 1.0 version
 * w = Word size in bits:      16, 32, 64
 * r = Number of rounds:       0, 1,..., 255
 * b = Number of bytes in key: 0, 1,..., 255
 * S - expand key table - derived from user's secret key
 * t - size of S table (depends on r) => 2 * (r + 1)
 *
 * Two magic consts:
 * P = odd((e - 2) * 2^w), (e - base of natural log)
 * Q = odd((phi - 1) * 2^w), (phi - golden ratio)
 *
 * Implemented only:
 * Nominal Standard (32-bit): RC5-32/12/16
 * Hardened (32-bit): RC5-32/20/16
 * Highest Security (64-bit): RC5-64/20/32
 */

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>

namespace client::crypto
{
// little-endian convention

template <
    std::uint8_t WORD_SIZE = 32,
    std::uint8_t N_ROUNDS = 12,
    std::uint8_t KEY_BYTES = 16
>
class RC5Cipher
{
    static_assert(WORD_SIZE == 32 || WORD_SIZE == 64, "RC5 WORD_SIZE must be 32 or 64");

    static constexpr std::uint8_t w_ { WORD_SIZE }; // 32/64
    static constexpr std::uint8_t r_ { N_ROUNDS };  // 12/20
    static constexpr std::uint8_t b_ { KEY_BYTES }; // 16/32
    static constexpr std::size_t u_ { w_ / 8UZ };   // Bytes per word
    static constexpr std::size_t block_bytes_ { 2UZ * u_ };

    using uint_word_t = std::conditional_t<w_ == 32UZ, std::uint32_t, std::uint64_t>;

    static constexpr std::size_t t_ { 2UZ * (static_cast<std::size_t>(r_) + 1UZ) };
    std::array<uint_word_t, t_> S_{};

    static constexpr uint_word_t P_
    {
        (w_ == 32UZ) ? static_cast<uint_word_t>(0xb7e15163U)
                     : static_cast<uint_word_t>(0xb7e151628aed2a6bULL)
    };
    static constexpr uint_word_t Q_
    {
        (w_ == 32UZ) ? static_cast<uint_word_t>(0x9e3779b9U)
                     : static_cast<uint_word_t>(0x9e3779b97f4a7c15ULL)
    };

public:
    constexpr explicit RC5Cipher(
        std::span<const std::byte> secret_key
    )
    {
        if (secret_key.size() != b_)
        {
            throw std::invalid_argument("Invalid key size for specified bytes in key (RC5)");
        }

        expand_keys(secret_key);
    }

    constexpr ~RC5Cipher()
    {
        if !consteval
        {
            volatile uint_word_t* ptr { S_.data() };
            for (auto i { 0UZ }; i < t_; ++i)
            {
                ptr[i] = 0;
            }
        }
    }

    constexpr void encrypt(
        std::span<const std::byte> in_block,
        std::span<std::byte> out_block
    ) const
    {
        validate_blocks(in_block, out_block);
        const auto [a, b] { load_block(in_block) };
        const auto [ca, cb] { encrypt_words(a, b) };
        store_block(ca, cb, out_block);
    }

    constexpr void decrypt(
        std::span<const std::byte> in_block,
        std::span<std::byte> out_block
    ) const
    {
        validate_blocks(in_block, out_block);
        const auto [ca, cb] { load_block(in_block) };
        const auto [a, b] { decrypt_words(ca, cb) };
        store_block(a, b, out_block);
    }

private:
    static constexpr void validate_blocks(
        std::span<const std::byte> in_block,
        std::span<std::byte> out_block
    )
    {
        if (in_block.size() != block_bytes_ || out_block.size() != block_bytes_)
        {
            throw std::invalid_argument("Invalid block size for RC5Cipher");
        }
    }

    constexpr void expand_keys(
        std::span<const std::byte> secret_key
    ) noexcept
    {
        const std::size_t c { std::max((b_ + u_ - 1UZ) / u_, 1UZ) };
        std::array<uint_word_t, c> L{};
        for (std::size_t i { 0UZ }; i < b_; ++i)
        {
            const std::size_t word_idx { i / u_ };
            const std::size_t shift_bits { (i % u_) * 8UZ };
            L[word_idx] |= static_cast<uint_word_t>(std::to_integer<unsigned>(secret_key[i])) << shift_bits;
        }

        S_[0] = P_;
        for (auto i { 1UZ }; i < t_; ++i)
        {
            S_[i] = S_[i - 1] + Q_;
        }

        uint_word_t A { 0 };
        uint_word_t B { 0 };
        std::size_t i { 0UZ };
        std::size_t j { 0UZ };

        const std::size_t steps { 3UZ * std::max(t_, c) };
        for (auto step { 0UZ }; step < steps; ++step)
        {
            const uint_word_t sum_ab { static_cast<uint_word_t>(A + B) };

            const int shift1 { static_cast<int>(3U & (w_ - 1U)) };
            A = S_[i] = std::rotl(static_cast<uint_word_t>(S_[i] + sum_ab), shift1);

            const int shift2 { static_cast<int>(sum_ab) };
            B = L[j] = std::rotl(static_cast<uint_word_t>(L[j] + sum_ab), shift2);

            i = (i + 1UZ) % t_;
            j = (j + 1UZ) % c;
        }
    }

    [[nodiscard]]
    static constexpr auto load_uint_word(
        std::span<const std::byte> src
    ) noexcept
        -> uint_word_t
    {
        uint_word_t value { 0 };
        for (std::size_t idx { 0UZ }; idx < u_; ++idx)
        {
            value |= static_cast<uint_word_t>(std::to_integer<unsigned>(src[idx])) << (idx * 8UZ);
        }
        return value;
    }

    static constexpr void store_uint_word(
        uint_word_t value,
        std::span<std::byte> dst
    ) noexcept
    {
        for (std::size_t idx { 0UZ }; idx < u_; ++idx)
        {
            dst[idx] = static_cast<std::byte>((value >> (idx * 8UZ)) & 0xFFU);
        }
    }

    [[nodiscard]]
    static constexpr auto load_block(
        std::span<const std::byte> block
    ) noexcept
        -> std::pair<uint_word_t, uint_word_t>
    {
        return { load_uint_word(block.first(u_)), load_uint_word(block.last(u_)) };
    }

    static constexpr void store_block(
        uint_word_t a,
        uint_word_t b,
        std::span<std::byte> block
    ) noexcept
    {
        store_uint_word(a, block.first(u_));
        store_uint_word(b, block.last(u_));
    }

    [[nodiscard]]
    constexpr auto encrypt_words(
        uint_word_t plain_a,
        uint_word_t plain_b
    ) const noexcept
        -> std::pair<uint_word_t, uint_word_t>
    {
        uint_word_t A { static_cast<uint_word_t>(plain_a + S_[0]) };
        uint_word_t B { static_cast<uint_word_t>(plain_b + S_[1]) };

        for (auto round { 1UZ }; round <= r_; ++round)
        {
            const int shift_a { static_cast<int>(B & static_cast<uint_word_t>(w_ - 1U)) };
            A = static_cast<uint_word_t>(std::rotl(A ^ B, shift_a)) + S_[2UZ * round];

            const int shift_b { static_cast<int>(A & static_cast<uint_word_t>(w_ - 1U)) };
            B = static_cast<uint_word_t>(std::rotl(B ^ A, shift_b)) + S_[2UZ * round + 1];
        }

        return { A, B };
    }

    [[nodiscard]]
    constexpr auto decrypt_words(
        uint_word_t cipher_a,
        uint_word_t cipher_b
    ) const noexcept
        -> std::pair<uint_word_t, uint_word_t>
    {
        uint_word_t A { cipher_a };
        uint_word_t B { cipher_b };

        for (std::size_t round { r_ }; round >= 1U; --round)
        {
            const uint_word_t sub_b { static_cast<uint_word_t>(B - S_[2UZ * round + 1UZ]) };
            const int shift_b { static_cast<int>(A & static_cast<uint_word_t>(w_ - 1U)) };
            B = static_cast<uint_word_t>(std::rotr(sub_b, shift_b) ^ A);

            const uint_word_t sub_a { static_cast<uint_word_t>(A - S_[2UZ * round]) };
            const int shift_a { static_cast<int>(B & static_cast<uint_word_t>(w_ - 1U)) };
            A = static_cast<uint_word_t>(std::rotr(sub_a, shift_a) ^ B);
        }

        const uint_word_t plain_b { static_cast<uint_word_t>(B - S_[1]) };
        const uint_word_t plain_a { static_cast<uint_word_t>(A - S_[0]) };

        return { plain_a, plain_b };
    }
};

} // namespace client::crypto

#endif // CLIENT_CRYPTO_RC5_CIPHER_HPP
