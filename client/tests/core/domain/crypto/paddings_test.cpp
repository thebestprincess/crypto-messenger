#include "core/domain/crypto/paddings.hpp"
#include <array>
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

using domain::add_padding;
using domain::remove_padding;
using domain::PaddingError;

TEST(PaddingsTest, AppendsFullBlockWhenAlreadyAligned)
{
    constexpr std::array<std::byte, 8> input {std::byte{0xFF}};
    for (const auto padding : shd::allowed_paddings(shd::Mode::CBC))
    {
        SCOPED_TRACE(shd::padding_to_sv(padding));
        std::array<std::byte, 16> output {};
        ASSERT_EQ(add_padding(input, output, padding), output.size());
        const auto size { padding == shd::Padding::Zeros ? std::optional{input.size()} : std::nullopt };
        const auto restored { remove_padding(output, padding, size) };
        ASSERT_TRUE(restored);
        EXPECT_THAT(*restored, testing::ElementsAreArray(input));
    }
}

TEST(PaddingsTest, RejectsShortDestinationAndMalformedSuffixes)
{
    std::array<std::byte, 8> bytes {};
    EXPECT_EQ(add_padding(bytes, bytes, shd::Padding::PKCS7), std::unexpected(PaddingError::OutputTooSmall));
    bytes.back() = std::byte{2};
    const auto pkcs7 { remove_padding(bytes, shd::Padding::PKCS7) };
    ASSERT_FALSE(pkcs7);
    EXPECT_EQ(pkcs7.error(), PaddingError::InvalidPadding);
    bytes[6] = std::byte{1};
    const auto ansi { remove_padding(bytes, shd::Padding::ANSI_X923) };
    ASSERT_FALSE(ansi);
    EXPECT_EQ(ansi.error(), PaddingError::InvalidPadding);
}

TEST(PaddingsTest, PreservesTrailingZeroWhenPlaintextSizeIsProvided)
{
    const std::array<std::byte, 2> input {std::byte{1}, std::byte{}};
    std::array<std::byte, 8> output {};
    ASSERT_EQ(add_padding(input, output, shd::Padding::Zeros), output.size());
    EXPECT_FALSE(remove_padding(output, shd::Padding::Zeros));
    const auto restored { remove_padding(output, shd::Padding::Zeros, input.size()) };
    ASSERT_TRUE(restored);
    EXPECT_THAT(*restored, testing::ElementsAreArray(input));
}

} // namespace
} // namespace client::test
