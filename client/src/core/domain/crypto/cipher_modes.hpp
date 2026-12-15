#pragma once

#include "concepts.hpp"

#include <algorithm>
#include <functional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string_view>
#include <array>

namespace client::domain
{
namespace detail
{

template<std::size_t Size>
auto copy_state(std::span<const std::byte> bytes) -> std::array<std::byte, Size>
{
    std::array<std::byte, Size> state;
    std::ranges::copy(bytes, state.begin());
    return state;
}

} // namespace detail

template<SymmetricCipher Cipher>
class ECB final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t IvSize { 0 };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv = {}
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and destination must be large enough");
        if (!iv.empty())
            throw std::invalid_argument("Invalid IV size");

        const size_t num_blocks { (src.size() + BlockSize - 1) / BlockSize };

        auto indices = std::views::iota(0uz, num_blocks);
        std::for_each(
            indices.begin(),
            indices.end(),
            [this, src, dst](size_t i)
            {
                auto curr_src { src.subspan(i * BlockSize, BlockSize).first<BlockSize>() };
                auto curr_dst { dst.subspan(i * BlockSize, BlockSize).first<BlockSize>() };

                cipher_.encrypt(curr_src,  curr_dst);
            }
        );
        return {};
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv = {}
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and dst must be large enough");
        if (!iv.empty())
            throw std::invalid_argument("Invalid IV size");

        auto src_blocks { src | std::views::chunk(BlockSize) };
        auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        auto src_dst_blocks { std::views::zip(src_blocks, dst_blocks) };

        std::for_each(
            src_dst_blocks.begin(),
            src_dst_blocks.end(),
            [this](auto src_dst_chunks)
            {
                auto&& [src_chunk, dst_chunk] { src_dst_chunks };

                std::span<const std::byte, BlockSize> src_span { src_chunk.data(), BlockSize };
                std::span<std::byte, BlockSize> dst_span { dst_chunk.data(), BlockSize };

                cipher_.decrypt(src_span,  dst_span);
            }
        );
        return {};
    }

    static constexpr std::string_view string() { return "ECB"; };
};

template<SymmetricCipher Cipher>
class CBC final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t IvSize { BlockSize };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and dst must be large enough");
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");

        auto src_blocks { src | std::views::chunk(BlockSize) };
        auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        std::span<const std::byte> prev_ct { iv };

        for (auto&& [src_chunk, dst_chunk] : std::views::zip(src_blocks, dst_blocks))
        {
            std::span<const std::byte, BlockSize> src_span { src_chunk.data(), BlockSize };
            std::span<std::byte, BlockSize> dst_span { dst_chunk.data(), BlockSize };

            std::ranges::transform(prev_ct, src_span, dst_span.begin(), std::bit_xor<>());
            cipher_.encrypt(dst_span, dst_span);

            prev_ct = dst_span;
        }
        return detail::copy_state<IvSize>(prev_ct);
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and dst must be large enough");
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");

        auto previous { detail::copy_state<IvSize>(iv) };
        for (size_t offset { 0 }; offset < src.size(); offset += BlockSize)
        {
            const auto ciphertext { src.subspan(offset, BlockSize) };
            const auto plaintext { dst.subspan(offset, BlockSize) };
            const auto next { detail::copy_state<IvSize>(ciphertext) };
            cipher_.decrypt(ciphertext, plaintext);
            std::ranges::transform(plaintext, previous, plaintext.begin(), std::bit_xor<>{});
            previous = next;
        }
        return previous;
    }

    static constexpr std::string_view string() { return "CBC"; };
};

template<SymmetricCipher Cipher>
class PCBC final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t IvSize { BlockSize };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and dst must be large enough");
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");

        auto src_blocks { src | std::views::chunk(BlockSize) };
        auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        std::array<std::byte, BlockSize> prev_xor{};
        std::ranges::copy(iv, prev_xor.begin());
        std::span prev_xor_span { prev_xor };

        for (auto&& [src_chunk, dst_chunk] : std::views::zip(src_blocks, dst_blocks))
        {
            std::span<const std::byte, BlockSize> src_span{ src_chunk.data(), BlockSize };
            std::span<std::byte, BlockSize> dst_span{ dst_chunk.data(), BlockSize };

            std::array<std::byte, BlockSize> curr_plaintext{};
            std::ranges::copy(src_span, curr_plaintext.begin());

            std::ranges::transform(prev_xor_span, curr_plaintext, dst_span.begin(), std::bit_xor<>());
            cipher_.encrypt(dst_span, dst_span);

            std::ranges::transform(dst_span, curr_plaintext, prev_xor_span.begin(), std::bit_xor<>());
        }
        return prev_xor;
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (src.size() % BlockSize != 0 || dst.size() < src.size())
            throw std::invalid_argument("Size must be a multiple of BlockSize and dst must be large enough");
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");

        const auto src_blocks { src | std::views::chunk(BlockSize) };
        const auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        std::array<std::byte, BlockSize> prev_xor{};
        std::ranges::copy(iv, prev_xor.begin());
        std::span prev_xor_span { prev_xor };

        for (auto&& [src_chunk, dst_chunk] : std::views::zip(src_blocks, dst_blocks))
        {
            std::span<const std::byte, BlockSize> src_span{ src_chunk.data(), BlockSize };
            std::span<std::byte, BlockSize> dst_span{ dst_chunk.data(), BlockSize };

            const auto ciphertext { detail::copy_state<BlockSize>(src_span) };
            cipher_.decrypt(src_span, dst_span);
            std::ranges::transform(dst_span, prev_xor_span, dst_span.begin(), std::bit_xor<>());
            std::ranges::transform(dst_span, ciphertext, prev_xor_span.begin(), std::bit_xor<>());
        }
        return prev_xor;
    }

    static constexpr std::string_view string() { return "PCBC"; };
};

template<SymmetricCipher Cipher>
class CFB final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t IvSize { BlockSize };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");
        if (dst.size() < src.size())
            throw std::invalid_argument("Destination is too small");

        const auto src_blocks { src | std::views::chunk(BlockSize) };
        auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        std::array<std::byte, BlockSize> prev_ct{};
        std::ranges::copy(iv, prev_ct.begin());
        std::span prev_cipher_text{ prev_ct };
        for (auto&& [src_chunk, dst_chunk] : std::views::zip(src_blocks, dst_blocks))
        {
            cipher_.encrypt(prev_cipher_text, prev_cipher_text);
            std::ranges::transform(src_chunk, prev_cipher_text, dst_chunk.begin(), std::bit_xor<>());

            std::ranges::copy(dst_chunk, prev_cipher_text.begin());
        }
        return prev_ct;
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");
        if (dst.size() < src.size())
            throw std::invalid_argument("Destination is too small");

        auto previous { detail::copy_state<IvSize>(iv) };
        for (size_t offset { 0 }; offset < src.size(); offset += BlockSize)
        {
            const auto count { std::min(BlockSize, src.size() - offset) };
            const auto ciphertext { src.subspan(offset, count) };
            std::array<std::byte, BlockSize> keystream;
            cipher_.encrypt(previous, keystream);
            previous = keystream;
            std::ranges::copy(ciphertext, previous.begin());
            std::ranges::transform(ciphertext, keystream, dst.subspan(offset, count).begin(), std::bit_xor<>());
        }
        return previous;
    }

    static constexpr std::string_view string() { return "CFB"; };
};

template<SymmetricCipher Cipher>
class OFB final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t IvSize { BlockSize };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (iv.size() != BlockSize)
            throw std::invalid_argument("Invalid IV size");
        if (dst.size() < src.size())
            throw std::invalid_argument("Destination is too small");

        const auto src_blocks { src | std::views::chunk(BlockSize) };
        auto dst_blocks { dst.first(src.size()) | std::views::chunk(BlockSize) };

        std::array<std::byte, BlockSize> prev_iv{};
        std::ranges::copy(iv, prev_iv.begin());
        std::span prev_iv_span { prev_iv };

        for (auto&& [src_chunk, dst_chunk] : std::views::zip(src_blocks, dst_blocks))
        {
            cipher_.encrypt(prev_iv_span, prev_iv_span);
            std::ranges::transform(src_chunk, prev_iv_span, dst_chunk.begin(), std::bit_xor<>());
        }
        return prev_iv;
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        return encrypt_blocks(src, dst, iv);
    }

    static constexpr std::string_view string() { return "OFB"; };
};

template<SymmetricCipher Cipher, bool UseRandomDelta = false>
class CTR final
{
    Cipher cipher_{};

public:
    static constexpr size_t BlockSize { Cipher::BlockSize };
    static constexpr size_t DeltaSize { UseRandomDelta ? BlockSize / 2 : 0 };
    static constexpr size_t IvSize { BlockSize + DeltaSize };

    static_assert(!UseRandomDelta || (BlockSize >= 2 && BlockSize % 2 == 0));

    void set_key(std::span<const std::byte> key)
    {
        cipher_.set_key(key);
    }

    auto encrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        if (iv.size() != IvSize)
            throw std::invalid_argument("Invalid IV size");
        if (dst.size() < src.size())
            throw std::invalid_argument("Destination is too small");

        const auto num_blocks { src.size() / BlockSize + (src.size() % BlockSize != 0 ? 1UZ : 0UZ) };
        auto state { detail::copy_state<IvSize>(iv) };
        const auto counter { std::span{state}.template first<BlockSize>() };
        const auto delta { counter_step(state) };
        for (size_t index { 0 }; index < num_blocks; ++index)
        {
            std::array<std::byte, BlockSize> encrypted_counter{};
            cipher_.encrypt(counter, encrypted_counter);

            const size_t offset { index * BlockSize };
            const size_t current_block_size { std::min(BlockSize, src.size() - offset) };
            const auto curr_src { src.subspan(offset, current_block_size) };
            const auto curr_dst { dst.subspan(offset, current_block_size) };
            std::ranges::transform(curr_src, encrypted_counter, curr_dst.begin(), std::bit_xor<>());
            advance_counter(counter, delta);
        }
        return state;
    }

    auto decrypt_blocks(
        std::span<const std::byte> src,
        std::span<std::byte> dst,
        std::span<const std::byte> iv
    )
        -> std::array<std::byte, IvSize>
    {
        return encrypt_blocks(src, dst, iv);
    }

    static constexpr std::string_view string()
    {
        return UseRandomDelta ? "RandomDelta" : "CTR";
    }

private:
    [[nodiscard]]
    static auto counter_step(std::span<const std::byte, IvSize> state)
        -> std::span<const std::byte>
    {
        if constexpr (UseRandomDelta)
        {
            const auto delta { state.template last<DeltaSize>() };
            if (std::ranges::all_of(delta, [](std::byte byte) { return byte == std::byte{}; }))
            {
                throw std::invalid_argument("Random Delta step must be nonzero");
            }
            return delta;
        }
        else
        {
            static constexpr std::array unit_step { std::byte{1} };
            return unit_step;
        }
    }

    static void advance_counter(
        std::span<std::byte, BlockSize> counter,
        std::span<const std::byte> delta
    ) noexcept
    {
        auto remaining { delta.size() };
        unsigned int carry {};
        for (auto& byte : counter | std::views::reverse)
        {
            const auto step { remaining == 0 ? 0U : std::to_integer<unsigned int>(delta[--remaining]) };
            const auto sum { std::to_integer<unsigned int>(byte) + step + carry };
            byte = static_cast<std::byte>(sum & 0xFFU);
            carry = sum >> 8;
            if (remaining == 0 && carry == 0)
            {
                break;
            }
        }
    }
};

template<SymmetricCipher Cipher>
using RandomDelta = CTR<Cipher, true>;

} // namespace::mode
