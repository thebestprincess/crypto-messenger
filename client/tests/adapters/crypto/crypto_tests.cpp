#include "adapters/driven/crypto/camellia_cipher.hpp"
#include "adapters/driven/crypto/crypto_provider.hpp"
#include "adapters/driven/crypto/rc5_cipher.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string_view>

namespace
{

constexpr std::array camellia_algorithms {
    shd::Algorithm::Camellia128, shd::Algorithm::Camellia192, shd::Algorithm::Camellia256
};

auto bytes_from_hex(std::string_view input)
    -> std::vector<std::byte>
{
    if (input.size() % 2 != 0)
    {
        throw std::invalid_argument("Invalid test vector length");
    }
    std::vector<std::byte> bytes;
    for (auto offset { 0UZ }; offset < input.size(); offset += 2)
    {
        unsigned value {};
        const auto* begin { input.data() + offset };
        const auto* end { begin + 2 };
        const auto result { std::from_chars(begin, end, value, 16) };
        if (result.ec != std::errc{} || result.ptr != end)
        {
            throw std::invalid_argument("Invalid test vector");
        }
        bytes.push_back(static_cast<std::byte>(value));
    }
    return bytes;
}

class CamelliaVectorTest : public testing::TestWithParam<std::size_t> {};

TEST_P(CamelliaVectorTest, EncryptsAndDecryptsPublishedVector)
{
    // RFC 3713, Appendix A.
    constexpr std::string_view plaintext_hex { "0123456789abcdeffedcba9876543210" };
    constexpr std::array<std::string_view, 3> ciphertexts {
        "67673138549669730857065648eabe43",
        "b4993401b3e996f84ee5cee7d79b09b9",
        "9acc237dff16d76c20ef7c919e3a7509"
    };
    const auto plaintext { bytes_from_hex(plaintext_hex) };
    const auto max_key { bytes_from_hex("0123456789abcdeffedcba987654321000112233445566778899aabbccddeeff") };
    client::crypto::CamelliaCipher cipher;
    const auto index { GetParam() };
    const auto algorithm { camellia_algorithms[index] };
    const auto key { std::span{max_key}.first(shd::get_key_size_bytes(algorithm)) };
    const auto expected { bytes_from_hex(ciphertexts[index]) };
    cipher.set_key(key);

    auto encrypted { plaintext };
    cipher.encrypt(encrypted, encrypted);
    EXPECT_EQ(encrypted, expected);
    std::array<std::byte, client::crypto::CamelliaCipher::BlockSize> decrypted {};
    cipher.decrypt(expected, decrypted);
    EXPECT_TRUE(std::ranges::equal(decrypted, plaintext));
    cipher.decrypt(encrypted, encrypted);
    EXPECT_EQ(encrypted, plaintext);
}

INSTANTIATE_TEST_SUITE_P(KeySizes, CamelliaVectorTest, testing::Values(0UZ, 1UZ, 2UZ),
    [](const testing::TestParamInfo<std::size_t>& info)
    {
        return "Key" + std::to_string(shd::get_key_size_bytes(camellia_algorithms[info.param]) * 8);
    });

template<
    std::uint8_t WordSize,
    std::uint8_t Rounds,
    std::uint8_t KeyBytes
>
void check_rc5_vector(
    std::string_view key_hex,
    std::string_view plain_hex,
    std::string_view cipher_hex
)
{
    const auto key { bytes_from_hex(key_hex) };
    const auto plaintext { bytes_from_hex(plain_hex) };
    const auto expected { bytes_from_hex(cipher_hex) };
    const client::crypto::RC5Cipher<WordSize, Rounds, KeyBytes> cipher(key);

    auto encrypted { plaintext };
    cipher.encrypt(encrypted, encrypted);
    auto decrypted { expected };
    cipher.decrypt(decrypted, decrypted);
    EXPECT_EQ(encrypted, expected);
    EXPECT_EQ(decrypted, plaintext);
    cipher.decrypt(encrypted, encrypted);
    EXPECT_EQ(encrypted, plaintext);
}

TEST(Rc5VectorTest, MatchesPublishedRc5_32_12Vectors)
{
    // Rivest, The RC5 Encryption Algorithm, Appendix (ciphertext words encoded little-endian).
    check_rc5_vector<32, 12, 16>("00000000000000000000000000000000",
        "0000000000000000", "21a5dbee154b8f6d");
    check_rc5_vector<32, 12, 16>("915f4619be41b2516355a50110a9ce91",
        "21a5dbee154b8f6d", "f7c013ac5b2b8952");
    check_rc5_vector<32, 12, 16>("783348e75aeb0f2fd7b169bb8dc16787",
        "f7c013ac5b2b8952", "2f42b3b70369fc92");
}

TEST(Rc5VectorTest, MatchesRfc2040Vectors)
{
    // RFC 2040 §9.3. Single-block CBC with IV = 0 is raw block encryption.
    // With zero plaintext and zero rounds, the result consists of S[0] and S[1].
    check_rc5_vector<32, 0, 1>("00", "0000000000000000", "7a7bba4d79111d1e");
    check_rc5_vector<32, 12, 5>("0102030405", "ffffffffffffffff", "97e0787837ed317f");
    check_rc5_vector<32, 12, 8>("0102030405060708", "ffffffffffffffff", "e493f1c1bb4d6e8c");
}

TEST(Rc5VectorTest, Matches20RoundApplicationVectors)
{
    // Independent calculation from RFC 2040 §§5–6 for the two 20-round application profiles.
    check_rc5_vector<32, 20, 16>("000102030405060708090a0b0c0d0e0f",
        "08090a0b0c0d0e0f", "965c74f453c5b191");
    check_rc5_vector<64, 20, 32>("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
        "101112131415161718191a1b1c1d1e1f", "87c18369b678937d604dbe870e4978e1");
}

TEST(RandomDeltaConfigTest, ParsesModeAndRequiresNoPadding)
{
    const auto mode { shd::mode_from_string("random_delta") };
    ASSERT_TRUE(mode);
    EXPECT_EQ(shd::mode_to_sv(*mode), "random_delta");
    EXPECT_TRUE(shd::ChatConfig::create(shd::Algorithm::Camellia128, *mode, shd::Padding::None));
    EXPECT_FALSE(shd::ChatConfig::create(shd::Algorithm::Camellia128, *mode, shd::Padding::PKCS7));
    EXPECT_EQ(shd::get_iv_size_bytes(shd::Algorithm::Camellia128, *mode), 24UZ);
    EXPECT_EQ(shd::get_iv_size_bytes(shd::Algorithm::RC5_32_12_16, *mode), 12UZ);
}

class CryptoProviderStreamTest : public testing::TestWithParam<shd::ChatConfig> {};

TEST_P(CryptoProviderStreamTest, RoundTripsFragmentsAcrossBlockBoundary)
{
    const auto config { GetParam() };
    const client::adapters::driven::CryptoProvider provider;
    std::array<std::byte, 32> key_bytes {};
    const auto key { std::span{key_bytes}.first(shd::get_key_size_bytes(config.algorithm())) };
    const auto encryptor { provider.open(config, key) };
    const auto decryptor { provider.open(config, key) };
    ASSERT_TRUE(encryptor);
    ASSERT_TRUE(decryptor);
    EXPECT_FALSE(provider.open(config, key.first(key.size() - 1)));

    const auto block_size { shd::get_block_size_bytes(config.algorithm()) };
    std::array<std::byte, shd::InitializationVector::max_bytes> iv_bytes {};
    iv_bytes[block_size - 1] = std::byte{0xFF};
    std::optional<shd::InitializationVector> iv;
    const auto iv_size { shd::get_iv_size_bytes(config.algorithm(), config.mode()) };
    if (iv_size != 0)
    {
        const auto iv_span { std::span{iv_bytes}.first(iv_size) };
        if (config.mode() == shd::Mode::RandomDelta)
        {
            const auto zero_delta { *shd::InitializationVector::from_bytes(iv_span, iv_size) };
            const auto wrong_size { *shd::InitializationVector::from_bytes(iv_span.first(block_size), block_size) };
            EXPECT_FALSE((*encryptor)->encrypt(iv_span.first(block_size), zero_delta, true));
            EXPECT_FALSE((*decryptor)->decrypt(iv_span.first(block_size), zero_delta, true));
            EXPECT_FALSE((*decryptor)->decrypt(iv_span.first(block_size), wrong_size, true));
            std::ranges::fill(iv_span.first(block_size), std::byte{0xFF});
            iv_span.back() = std::byte{2};
        }
        iv = *shd::InitializationVector::from_bytes(iv_span, iv_size);
    }

    const auto plaintext { bytes_from_hex("00112233445566778899aabbccddeeff112200") };
    const auto first { std::span{plaintext}.first(block_size) };
    const auto last { std::span{plaintext}.subspan(first.size()) };
    const auto encrypted_first { (*encryptor)->encrypt(first, iv, false) };
    ASSERT_TRUE(encrypted_first);
    ASSERT_EQ(encrypted_first->next_state.has_value(), iv.has_value());
    if (config.mode() == shd::Mode::CTR)
    {
        const auto counter { encrypted_first->next_state->bytes() };
        EXPECT_EQ(counter.back(), std::byte{});
        EXPECT_EQ(counter[counter.size() - 2], std::byte{1});
    }

    if (config.mode() == shd::Mode::RandomDelta)
    {
        const auto state { encrypted_first->next_state->bytes() };
        const auto counter { state.first(block_size) };
        const auto step { state.subspan(block_size) };
        EXPECT_EQ(counter.back(), std::byte{1});
        EXPECT_TRUE(std::ranges::all_of(counter.first(block_size - 1),
                                       [](std::byte byte) { return byte == std::byte{}; }));
        EXPECT_TRUE(std::ranges::equal(step, iv->bytes().subspan(block_size)));
    }

    const auto encrypted_last { (*encryptor)->encrypt(last, encrypted_first->next_state, true) };
    ASSERT_TRUE(encrypted_last);
    if (config.mode() == shd::Mode::RandomDelta)
    {
        const auto whole { (*encryptor)->encrypt(plaintext, iv, true) };
        ASSERT_TRUE(whole);
        ASSERT_EQ(whole->bytes.size(), plaintext.size());
        EXPECT_TRUE(std::ranges::equal(std::span{whole->bytes}.first(first.size()), encrypted_first->bytes));
        EXPECT_TRUE(std::ranges::equal(std::span{whole->bytes}.subspan(first.size()), encrypted_last->bytes));
    }

    const auto decrypted_first { (*decryptor)->decrypt(encrypted_first->bytes, iv, false) };
    ASSERT_TRUE(decrypted_first);
    EXPECT_TRUE(std::ranges::equal(decrypted_first->bytes, first));
    std::optional<std::uint32_t> size;
    if (config.pad() == shd::Padding::Zeros)
    {
        size = static_cast<std::uint32_t>(last.size());
    }
    const auto decrypted_last {
        (*decryptor)->decrypt(encrypted_last->bytes, decrypted_first->next_state, true, size)
    };
    ASSERT_TRUE(decrypted_last);
    EXPECT_TRUE(std::ranges::equal(decrypted_last->bytes, last));
}

auto supported_configs()
    -> std::vector<shd::ChatConfig>
{
    std::vector<shd::ChatConfig> configs;
    for (const auto algorithm : magic_enum::enum_values<shd::Algorithm>())
    {
        for (const auto mode : magic_enum::enum_values<shd::Mode>())
        {
            for (const auto padding : shd::allowed_paddings(mode))
            {
                configs.push_back(shd::ChatConfig::create(algorithm, mode, padding).value());
            }
        }
    }
    return configs;
}

INSTANTIATE_TEST_SUITE_P(SupportedConfigs, CryptoProviderStreamTest, testing::ValuesIn(supported_configs()),
    [](const testing::TestParamInfo<shd::ChatConfig>& info)
    {
        return std::string(shd::algorithm_to_sv(info.param.algorithm())) + "_"
            + std::string(shd::mode_to_sv(info.param.mode())) + "_"
            + std::string(shd::padding_to_sv(info.param.pad()));
    });

} // namespace
