#include "shared/chat_config.hpp"

#include <gtest/gtest.h>

namespace
{

using shd::Algorithm;
using shd::ChatConfig;
using shd::ConfigError;
using shd::Mode;
using shd::Padding;

TEST(ChatConfigTest, DefaultIsCamellia128CbcWithPkcs7)
{
    const ChatConfig config;
    EXPECT_EQ(config.algorithm(), Algorithm::Camellia128);
    EXPECT_EQ(config.mode(), Mode::CBC);
    EXPECT_EQ(config.pad(), Padding::PKCS7);
    EXPECT_EQ(config, ChatConfig::create(Algorithm::Camellia128, Mode::CBC, Padding::PKCS7).value());
}

TEST(ChatConfigTest, RejectsInvalidEnumerationValues)
{
    const auto invalid_algorithm { ChatConfig::create(static_cast<Algorithm>(255), Mode::CBC, Padding::PKCS7) };
    const auto invalid_mode { ChatConfig::create(Algorithm::Camellia128, static_cast<Mode>(255), Padding::PKCS7) };
    const auto invalid_padding { ChatConfig::create(Algorithm::Camellia128, Mode::CBC, static_cast<Padding>(255)) };

    ASSERT_FALSE(invalid_algorithm);
    ASSERT_FALSE(invalid_mode);
    ASSERT_FALSE(invalid_padding);
    EXPECT_EQ(invalid_algorithm.error(), ConfigError::InvalidAlgorithm);
    EXPECT_EQ(invalid_mode.error(), ConfigError::InvalidMode);
    EXPECT_EQ(invalid_padding.error(), ConfigError::ModeWithoutPadding);
}

TEST(ChatConfigTest, EnforcesPaddingForEverySupportedMode)
{
    constexpr std::array padded_modes { Mode::ECB, Mode::CBC, Mode::PCBC };
    constexpr std::array streaming_modes { Mode::CFB, Mode::OFB, Mode::CTR, Mode::RandomDelta };
    constexpr std::array paddings { Padding::None, Padding::Zeros, Padding::ANSI_X923,
                                    Padding::PKCS7, Padding::ISO_10126 };
    const auto check_modes = [&](auto modes, bool requires_padding)
    {
        for (const auto mode : modes)
        {
            SCOPED_TRACE(shd::mode_to_sv(mode));
            for (const auto padding : paddings)
            {
                SCOPED_TRACE(shd::padding_to_sv(padding));
                const auto config { ChatConfig::create(Algorithm::Camellia128, mode, padding) };
                if ((padding != Padding::None) == requires_padding)
                {
                    ASSERT_TRUE(config);
                    EXPECT_EQ(config->mode(), mode);
                    EXPECT_EQ(config->pad(), padding);
                }
                else
                {
                    ASSERT_FALSE(config);
                    EXPECT_EQ(config.error(), ConfigError::ModeWithoutPadding);
                }
            }
        }
    };
    check_modes(padded_modes, true);
    check_modes(streaming_modes, false);
}

TEST(ChatConfigTest, ReturnsExpectedKeyBlockAndIvSizes)
{
    struct ExpectedSizes { Algorithm algorithm; std::size_t block; std::size_t key; };
    constexpr std::array sizes {
        ExpectedSizes{Algorithm::Camellia128, 16, 16}, ExpectedSizes{Algorithm::Camellia192, 16, 24},
        ExpectedSizes{Algorithm::Camellia256, 16, 32}, ExpectedSizes{Algorithm::RC5_32_12_16, 8, 16},
        ExpectedSizes{Algorithm::RC5_32_20_16, 8, 16}, ExpectedSizes{Algorithm::RC5_64_20_32, 16, 32}
    };
    for (const auto& [algorithm, block, key] : sizes)
    {
        SCOPED_TRACE(shd::algorithm_to_sv(algorithm));
        EXPECT_EQ(shd::get_block_size_bytes(algorithm), block);
        EXPECT_EQ(shd::get_key_size_bytes(algorithm), key);
        for (const auto mode : {Mode::CBC, Mode::PCBC, Mode::CFB, Mode::OFB, Mode::CTR})
        {
            EXPECT_EQ(shd::get_iv_size_bytes(algorithm, mode), block);
        }
        EXPECT_EQ(shd::get_iv_size_bytes(algorithm, Mode::ECB), 0U);
        EXPECT_EQ(shd::get_iv_size_bytes(algorithm, Mode::RandomDelta), block + block / 2);
    }
}

TEST(ChatConfigTest, PublicNamesRoundTripAndParsingIsCaseInsensitive)
{
    for (const auto algorithm : magic_enum::enum_values<Algorithm>())
    {
        EXPECT_EQ(shd::algorithm_from_string(shd::algorithm_to_sv(algorithm)), algorithm);
    }
    for (const auto mode : magic_enum::enum_values<Mode>())
    {
        EXPECT_EQ(shd::mode_from_string(shd::mode_to_sv(mode)), mode);
    }
    for (const auto padding : magic_enum::enum_values<Padding>())
    {
        EXPECT_EQ(shd::padding_from_string(shd::padding_to_sv(padding)), padding);
    }
    EXPECT_EQ(shd::algorithm_from_string("CAMELLIA192"), Algorithm::Camellia192);
    EXPECT_EQ(shd::mode_from_string("RANDOM_DELTA"), Mode::RandomDelta);
    EXPECT_EQ(shd::padding_from_string("PkCs7"), Padding::PKCS7);
    EXPECT_FALSE(shd::algorithm_from_string("unknown"));
    EXPECT_FALSE(shd::mode_from_string("unknown"));
    EXPECT_FALSE(shd::padding_from_string("unknown"));
}

} // namespace
