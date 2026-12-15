#include "camellia_cipher.hpp"

#include <bit>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace client::crypto
{
namespace
{

using Word = std::uint64_t;

struct WordPair
{
    Word high;
    Word low;
};

// SBOX1 and Sigma constants from RFC 3713.
constexpr std::array<std::uint8_t, 256> sbox {
    112, 130, 44, 236, 179, 39, 192, 229, 228, 133, 87, 53, 234, 12, 174, 65,
    35, 239, 107, 147, 69, 25, 165, 33, 237, 14, 79, 78, 29, 101, 146, 189,
    134, 184, 175, 143, 124, 235, 31, 206, 62, 48, 220, 95, 94, 197, 11, 26,
    166, 225, 57, 202, 213, 71, 93, 61, 217, 1, 90, 214, 81, 86, 108, 77,
    139, 13, 154, 102, 251, 204, 176, 45, 116, 18, 43, 32, 240, 177, 132, 153,
    223, 76, 203, 194, 52, 126, 118, 5, 109, 183, 169, 49, 209, 23, 4, 215,
    20, 88, 58, 97, 222, 27, 17, 28, 50, 15, 156, 22, 83, 24, 242, 34,
    254, 68, 207, 178, 195, 181, 122, 145, 36, 8, 232, 168, 96, 252, 105, 80,
    170, 208, 160, 125, 161, 137, 98, 151, 84, 91, 30, 149, 224, 255, 100, 210,
    16, 196, 0, 72, 163, 247, 117, 219, 138, 3, 230, 218, 9, 63, 221, 148,
    135, 92, 131, 2, 205, 74, 144, 51, 115, 103, 246, 243, 157, 127, 191, 226,
    82, 155, 216, 38, 200, 55, 198, 59, 129, 150, 111, 75, 19, 190, 99, 46,
    233, 121, 167, 140, 159, 110, 188, 142, 41, 245, 249, 182, 47, 253, 180, 89,
    120, 152, 6, 106, 231, 70, 113, 186, 212, 37, 171, 66, 136, 162, 141, 250,
    114, 7, 185, 85, 248, 238, 172, 10, 54, 73, 42, 104, 60, 56, 241, 164,
    64, 40, 211, 123, 187, 201, 67, 193, 21, 227, 173, 244, 119, 199, 128, 158
};

constexpr std::array<Word, 6> sigma {
    0xA09E667F3BCC908BULL, 0xB67AE8584CAA73B2ULL, 0xC6EF372FE94F82BEULL,
    0x54FF53A5F1D36F1CULL, 0x10E527FADE682D1DULL, 0xB05688C2B3E6C1FDULL
};
constexpr std::size_t word_bytes { 8UZ };
constexpr std::size_t rounds_per_group { 6UZ };

auto load_word(
    std::span<const std::byte,
    word_bytes> bytes
) noexcept
    -> Word
{
    Word result {};
    for (const auto byte : bytes)
    {
        result = (result << 8) | std::to_integer<Word>(byte);
    }
    return result;
}

void store_word(
    Word word,
    std::span<std::byte,
    word_bytes> bytes
) noexcept
{
    for (auto index { bytes.size() }; index > 0; --index)
    {
        bytes[index - 1] = static_cast<std::byte>(word & 0xFFU);
        word >>= 8;
    }
}

auto rotate(
    WordPair words,
    unsigned int distance
) noexcept
    -> WordPair
{
    if (distance >= 64)
    {
        std::swap(words.high, words.low);
        distance -= 64;
    }
    if (distance == 0)
    {
        return words;
    }
    return {
        (words.high << distance) | (words.low >> (64 - distance)),
        (words.low << distance) | (words.high >> (64 - distance))
    };
}

auto f(
    Word input,
    Word key
) noexcept
    -> Word
{
    const auto x { input ^ key };
    const auto t1 { sbox[static_cast<std::uint8_t>(x >> 56)] };
    const auto t2 { std::rotl(sbox[static_cast<std::uint8_t>(x >> 48)], 1) };
    const auto t3 { std::rotr(sbox[static_cast<std::uint8_t>(x >> 40)], 1) };
    const auto t4 { sbox[std::rotl(static_cast<std::uint8_t>(x >> 32), 1)] };
    const auto t5 { std::rotl(sbox[static_cast<std::uint8_t>(x >> 24)], 1) };
    const auto t6 { std::rotr(sbox[static_cast<std::uint8_t>(x >> 16)], 1) };
    const auto t7 { sbox[std::rotl(static_cast<std::uint8_t>(x >> 8), 1)] };
    const auto t8 { sbox[static_cast<std::uint8_t>(x)] };

    return (static_cast<Word>(t1 ^ t3 ^ t4 ^ t6 ^ t7 ^ t8) << 56)
         | (static_cast<Word>(t1 ^ t2 ^ t4 ^ t5 ^ t7 ^ t8) << 48)
         | (static_cast<Word>(t1 ^ t2 ^ t3 ^ t5 ^ t6 ^ t8) << 40)
         | (static_cast<Word>(t2 ^ t3 ^ t4 ^ t5 ^ t6 ^ t7) << 32)
         | (static_cast<Word>(t1 ^ t2 ^ t6 ^ t7 ^ t8) << 24)
         | (static_cast<Word>(t2 ^ t3 ^ t5 ^ t7 ^ t8) << 16)
         | (static_cast<Word>(t3 ^ t4 ^ t5 ^ t6 ^ t8) << 8)
         | static_cast<Word>(t1 ^ t4 ^ t5 ^ t6 ^ t7);
}

auto fl(Word input, Word key) noexcept
    -> Word
{
    auto high { static_cast<std::uint32_t>(input >> 32) };
    auto low { static_cast<std::uint32_t>(input) };
    low ^= std::rotl(high & static_cast<std::uint32_t>(key >> 32), 1);
    high ^= low | static_cast<std::uint32_t>(key);
    return (static_cast<Word>(high) << 32) | low;
}

auto fl_inverse(
    Word input,
    Word key
) noexcept
    -> Word
{
    auto high { static_cast<std::uint32_t>(input >> 32) };
    auto low { static_cast<std::uint32_t>(input) };
    high ^= low | static_cast<std::uint32_t>(key);
    low ^= std::rotl(high & static_cast<std::uint32_t>(key >> 32), 1);
    return (static_cast<Word>(high) << 32) | low;
}

} // namespace

CamelliaCipher::~CamelliaCipher()
{
    for (const auto key_set : { std::span<Word>{whitening_keys_}, std::span<Word>{round_keys_},
                               std::span<Word>{linear_keys_} })
    {
        for (volatile Word& key : key_set)
        {
            key = 0;
        }
    }
}

void CamelliaCipher::set_key(std::span<const std::byte> key)
{
    if (key.size() != 16 && key.size() != 24 && key.size() != 32)
    {
        throw std::invalid_argument("Invalid Camellia key size");
    }

    const WordPair kl { load_word(key.first<word_bytes>()), load_word(key.subspan<8, word_bytes>()) };
    WordPair kr {};
    if (key.size() > 16)
    {
        kr.high = load_word(key.subspan<16, word_bytes>());
        kr.low = key.size() == 24 ? ~kr.high : load_word(key.subspan<24, word_bytes>());
    }

    WordPair ka { kl.high ^ kr.high, kl.low ^ kr.low };
    ka.low ^= f(ka.high, sigma[0]);
    ka.high ^= f(ka.low, sigma[1]);
    ka.high ^= kl.high;
    ka.low ^= kl.low;
    ka.low ^= f(ka.high, sigma[2]);
    ka.high ^= f(ka.low, sigma[3]);

    const auto ka15 { rotate(ka, 15) };
    const auto kl45 { rotate(kl, 45) };
    const auto ka45 { rotate(ka, 45) };
    const auto kl60 { rotate(kl, 60) };
    const auto kl77 { rotate(kl, 77) };
    const auto ka94 { rotate(ka, 94) };
    const auto kl111 { rotate(kl, 111) };

    if (key.size() == 16)
    {
        const auto kl15 { rotate(kl, 15) };
        const auto ka30 { rotate(ka, 30) };
        const auto ka60 { rotate(ka, 60) };
        const auto kl94 { rotate(kl, 94) };
        const auto ka111 { rotate(ka, 111) };

        whitening_keys_ = { kl.high, kl.low, ka111.high, ka111.low };
        round_keys_ = {
            ka.high, ka.low, kl15.high, kl15.low, ka15.high, ka15.low,
            kl45.high, kl45.low, ka45.high, kl60.low, ka60.high, ka60.low,
            kl94.high, kl94.low, ka94.high, ka94.low, kl111.high, kl111.low
        };
        linear_keys_ = { ka30.high, ka30.low, kl77.high, kl77.low };
        rounds_ = 18;
        return;
    }

    WordPair kb { ka.high ^ kr.high, ka.low ^ kr.low };
    kb.low ^= f(kb.high, sigma[4]);
    kb.high ^= f(kb.low, sigma[5]);

    const auto kr15 { rotate(kr, 15) };
    const auto kr30 { rotate(kr, 30) };
    const auto kb30 { rotate(kb, 30) };
    const auto kr60 { rotate(kr, 60) };
    const auto kb60 { rotate(kb, 60) };
    const auto ka77 { rotate(ka, 77) };
    const auto kr94 { rotate(kr, 94) };
    const auto kb111 { rotate(kb, 111) };

    whitening_keys_ = { kl.high, kl.low, kb111.high, kb111.low };
    round_keys_ = {
        kb.high, kb.low, kr15.high, kr15.low, ka15.high, ka15.low,
        kb30.high, kb30.low, kl45.high, kl45.low, ka45.high, ka45.low,
        kr60.high, kr60.low, kb60.high, kb60.low, kl77.high, kl77.low,
        kr94.high, kr94.low, ka94.high, ka94.low, kl111.high, kl111.low
    };
    linear_keys_ = { kr30.high, kr30.low, kl60.high, kl60.low, ka77.high, ka77.low };
    rounds_ = 24;
}

void CamelliaCipher::encrypt(
    std::span<const std::byte> in_block,
    std::span<std::byte> out_block
) const
{
    validate_blocks(in_block, out_block);
    auto left { load_word(in_block.first<word_bytes>()) ^ whitening_keys_[0] };
    auto right { load_word(in_block.last<word_bytes>()) ^ whitening_keys_[1] };

    for (auto round { 0UZ }; round < rounds_; round += 2)
    {
        right ^= f(left, round_keys_[round]);
        left ^= f(right, round_keys_[round + 1]);
        const auto completed { round + 2 };
        if (completed < rounds_ && completed % rounds_per_group == 0)
        {
            const auto key { (completed / rounds_per_group - 1) * 2 };
            left = fl(left, linear_keys_[key]);
            right = fl_inverse(right, linear_keys_[key + 1]);
        }
    }

    store_word(right ^ whitening_keys_[2], out_block.first<word_bytes>());
    store_word(left ^ whitening_keys_[3], out_block.last<word_bytes>());
}

void CamelliaCipher::decrypt(
    std::span<const std::byte> in_block,
    std::span<std::byte> out_block
) const
{
    validate_blocks(in_block, out_block);
    auto left { load_word(in_block.last<word_bytes>()) ^ whitening_keys_[3] };
    auto right { load_word(in_block.first<word_bytes>()) ^ whitening_keys_[2] };

    for (auto round { rounds_ }; round > 0; round -= 2)
    {
        left ^= f(right, round_keys_[round - 1]);
        right ^= f(left, round_keys_[round - 2]);
        const auto remaining { round - 2 };
        if (remaining > 0 && remaining % rounds_per_group == 0)
        {
            const auto key { (remaining / rounds_per_group - 1) * 2 };
            left = fl_inverse(left, linear_keys_[key]);
            right = fl(right, linear_keys_[key + 1]);
        }
    }

    store_word(left ^ whitening_keys_[0], out_block.first<word_bytes>());
    store_word(right ^ whitening_keys_[1], out_block.last<word_bytes>());
}

void CamelliaCipher::validate_blocks(
    std::span<const std::byte> in_block,
    std::span<std::byte> out_block
) const
{
    if (rounds_ == 0)
    {
        throw std::logic_error("Camellia key has not been set");
    }
    if (in_block.size() != BlockSize || out_block.size() != BlockSize)
    {
        throw std::invalid_argument("Invalid Camellia block size");
    }
}

} // namespace client::crypto
