#pragma once

#include <cstddef>
#include <span>

namespace client::test
{

class XorTestCipher
{
public:
    static constexpr std::size_t BlockSize { 8 };

    void set_key(std::span<const std::byte> key)
    {
        key_ = key.front();
    }

    void encrypt(
        std::span<const std::byte> input,
        std::span<std::byte> output
    ) const
    {
        for (std::size_t i {}; i < BlockSize; ++i)
        {
            output[i] = input[i] ^ key_;
        }
    }

    void decrypt(
        std::span<const std::byte> input,
        std::span<std::byte> output
    ) const
    {
        encrypt(input, output);
    }

private:
    std::byte key_ {};
};

} // namespace client::test
