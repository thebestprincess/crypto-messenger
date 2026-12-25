#include "core/domain/crypto/crypto_service.hpp"
#include "core/domain/crypto/cipher_modes.hpp"
#include "core/support/test_cipher.hpp"
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

using Mode = domain::CBC<XorTestCipher>;
using Context = domain::CipherContext<Mode>;

TEST(CipherContextTest, RoundTripsUnalignedInputWithPadding)
{
    const std::array key {std::byte{0x20}};
    const std::array<std::byte, Mode::IvSize> iv {std::byte{0x10}};
    const std::array input {std::byte{2}, std::byte{}, std::byte{3}};
    std::array<std::byte, Mode::BlockSize> ciphertext {};
    std::array<std::byte, Mode::BlockSize> output {};
    Context encryptor {key, shd::Padding::PKCS7, iv};
    Context decryptor {key, shd::Padding::PKCS7, iv};

    const auto encrypted_size { encryptor.async_encrypt(input, ciphertext).get() };
    ASSERT_EQ(encrypted_size, ciphertext.size());
    const auto decrypted_size { decryptor.async_decrypt(ciphertext, output).get() };
    ASSERT_EQ(decrypted_size, input.size());
    EXPECT_THAT(std::span{output}.first(decrypted_size), testing::ElementsAreArray(input));
}

TEST(CipherContextTest, ReportsInvalidIvAndUnalignedCiphertext)
{
    const std::array key {std::byte{1}};
    const std::array<std::byte, Mode::IvSize> iv {};
    EXPECT_THROW((Context{key, shd::Padding::PKCS7}), std::invalid_argument);
    Context context {key, shd::Padding::PKCS7, iv};
    std::array<std::byte, Mode::BlockSize> output {};
    EXPECT_THROW(context.async_decrypt(key, output).get(), std::runtime_error);
}

} // namespace
} // namespace client::test
