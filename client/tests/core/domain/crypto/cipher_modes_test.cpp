#include "core/domain/crypto/cipher_modes.hpp"
#include "core/support/test_cipher.hpp"
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

using Cbc = domain::CBC<XorTestCipher>;
static_assert(domain::SymmetricCipher<XorTestCipher>);
static_assert(domain::CipherMode<Cbc>);

TEST(CipherModesTest, CbcCarriesCiphertextBlockIntoNextChunk)
{
    const std::array key {std::byte{0x0F}};
    const std::array<std::byte, Cbc::IvSize> iv {std::byte{0xF0}};
    const std::array<std::byte, Cbc::BlockSize> plain {std::byte{0x01}};
    std::array<std::byte, Cbc::BlockSize> first {};
    std::array<std::byte, Cbc::BlockSize> second {};
    Cbc mode;
    mode.set_key(key);

    const auto next { mode.encrypt_blocks(plain, first, iv) };
    EXPECT_EQ(next, first);
    EXPECT_EQ(first.front(), std::byte{0xFE});
    const auto final { mode.encrypt_blocks(plain, second, next) };
    EXPECT_EQ(final, second);
    EXPECT_EQ(second, iv);
}

} // namespace
} // namespace client::test
