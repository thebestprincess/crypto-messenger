#include "core/domain/crypto/texts.hpp"
#include <sstream>
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

static_assert(!std::same_as<domain::PlainText, domain::CipherText>);

TEST(TextValuesTest, PreservesBinaryValuesAndRedactsOutput)
{
    const std::string bytes { "a\0b", 3 };
    const auto plain { domain::PlainText::create(bytes) };
    const auto cipher { domain::CipherText::create(bytes) };

    EXPECT_EQ(plain.value(), bytes);
    EXPECT_THAT(cipher.bytes(), testing::ElementsAre(std::byte{0x61}, std::byte{}, std::byte{0x62}));
    std::ostringstream stream;
    stream << plain << ' ' << cipher;
    EXPECT_EQ(stream.str(), "[REDACTED] [REDACTED]");
    EXPECT_EQ(std::format("{} {}", plain, cipher), "[REDACTED] [REDACTED]");
}

} // namespace
} // namespace client::test
