#include "crypto_provider.hpp"

#include "camellia_cipher.hpp"
#include "core/domain/crypto/cipher_modes.hpp"
#include "core/domain/crypto/paddings.hpp"
#include "rc5_cipher.hpp"

#include <algorithm>

namespace client::adapters::driven
{
namespace
{

using domain::ServerError;
using domain::ServerErrorKind;
using ports::driven::CipherChunk;

template<std::uint8_t WordSize, std::uint8_t Rounds, std::uint8_t KeyBytes>
class Rc5BlockCipher
{
public:
    static constexpr std::size_t BlockSize { WordSize / 4UZ };

    void set_key(std::span<const std::byte> key)
    {
        cipher_.emplace(key);
    }

    void encrypt(std::span<const std::byte> in, std::span<std::byte> out) const
    {
        cipher_->encrypt(in, out);
    }

    void decrypt(std::span<const std::byte> in, std::span<std::byte> out) const
    {
        cipher_->decrypt(in, out);
    }

private:
    std::optional<crypto::RC5Cipher<WordSize, Rounds, KeyBytes>> cipher_;
};

template<domain::CipherMode Mode>
class MessageCipher final : public ports::driven::IMessageCipher
{
public:
    MessageCipher(
        std::span<const std::byte> key,
        shd::Padding padding
    )
        : padding_(padding)
    {
        mode_.set_key(key);
    }

    auto encrypt(
        std::span<const std::byte> plaintext,
        const std::optional<shd::InitializationVector>& state,
        bool last
    )
        -> ports::ServerResult<CipherChunk> override
    {
        const auto count { last ? domain::padding_size<block_size>(plaintext.size(), padding_) : 0UZ };
        if (!valid_state(state) || (!last && plaintext.size() % block_size != 0)
            || (plaintext.empty() && count == 0)
            || plaintext.size() > shd::EncryptedFragment::max_payload_bytes - count)
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Invalid plaintext chunk or cipher state" });
        }

        const auto iv { state_bytes(state) };
        std::vector<std::byte> output(plaintext.size() + count);
        if (count != 0)
        {
            const auto padded { domain::add_padding<block_size>(plaintext, output, padding_) };
            if (!padded)
            {
                return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Could not apply message padding" });
            }
            plaintext = output;
        }

        const auto next { mode_.encrypt_blocks(plaintext, output, iv) };
        return CipherChunk { std::move(output), continuation(next, last) };
    }

    auto decrypt(
        std::span<const std::byte> ciphertext,
        const std::optional<shd::InitializationVector>& state,
        bool last,
        std::optional<std::uint32_t> plaintext_size
    )
        -> ports::ServerResult<CipherChunk> override
    {
        if (!valid_state(state) || ciphertext.empty()
            || ((!last || padding_ != shd::Padding::None) && ciphertext.size() % block_size != 0)
            || ciphertext.size() > shd::EncryptedFragment::max_payload_bytes
            || plaintext_size.has_value() != (last && padding_ == shd::Padding::Zeros))
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, "Invalid ciphertext chunk or cipher state" });
        }

        std::vector<std::byte> output(ciphertext.size());
        const auto next { mode_.decrypt_blocks(ciphertext, output, state_bytes(state)) };
        if (last)
        {
            const auto unpadded { domain::remove_padding<block_size>(output, padding_, plaintext_size) };
            if (!unpadded)
            {
                return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, "Invalid message padding" });
            }
            output.resize(unpadded->size());
        }
        return CipherChunk { std::move(output), continuation(next, last) };
    }

private:
    static constexpr std::size_t block_size { Mode::BlockSize };

    static auto state_bytes(const std::optional<shd::InitializationVector>& state) -> std::span<const std::byte>
    {
        return state ? state->bytes() : std::span<const std::byte>{};
    }

    static auto valid_state(const std::optional<shd::InitializationVector>& state) -> bool
    {
        const auto bytes { state_bytes(state) };
        if (bytes.size() != Mode::IvSize)
        {
            return false;
        }
        if constexpr (Mode::IvSize > block_size)
        {
            // Random Delta appends the nonzero step to its block-sized counter.
            return std::ranges::any_of(bytes.subspan(block_size),
                                       [](std::byte byte) { return byte != std::byte{}; });
        }
        return true;
    }

    static auto continuation(std::span<const std::byte> next, bool last)
        -> std::optional<shd::InitializationVector>
    {
        if (last || next.empty())
        {
            return std::nullopt;
        }
        return *shd::InitializationVector::from_bytes(next, Mode::IvSize);
    }

    Mode mode_;
    shd::Padding padding_;
};

template<typename Cipher>
auto open_mode(shd::ChatConfig config, std::span<const std::byte> key)
    -> std::unique_ptr<ports::driven::IMessageCipher>
{
    const auto padding { config.pad() };
    switch (config.mode())
    {
    case shd::Mode::ECB: return std::make_unique<MessageCipher<domain::ECB<Cipher>>>(key, padding);
    case shd::Mode::CBC: return std::make_unique<MessageCipher<domain::CBC<Cipher>>>(key, padding);
    case shd::Mode::PCBC: return std::make_unique<MessageCipher<domain::PCBC<Cipher>>>(key, padding);
    case shd::Mode::CFB: return std::make_unique<MessageCipher<domain::CFB<Cipher>>>(key, padding);
    case shd::Mode::OFB: return std::make_unique<MessageCipher<domain::OFB<Cipher>>>(key, padding);
    case shd::Mode::CTR: return std::make_unique<MessageCipher<domain::CTR<Cipher>>>(key, padding);
    case shd::Mode::RandomDelta: return std::make_unique<MessageCipher<domain::RandomDelta<Cipher>>>(key, padding);
    }
    std::unreachable();
}

} // namespace

auto CryptoProvider::open(
    shd::ChatConfig config,
    std::span<const std::byte> key
)
    const -> ports::ServerResult<std::unique_ptr<ports::driven::IMessageCipher>>
{
    if (key.size() != shd::get_key_size_bytes(config.algorithm()))
    {
        return std::unexpected(ServerError {
            ServerErrorKind::InvalidRequest, "Session key size does not match the chat algorithm"
        });
    }

    switch (config.algorithm())
    {
    case shd::Algorithm::Camellia128:
    case shd::Algorithm::Camellia192:
    case shd::Algorithm::Camellia256:
        return open_mode<crypto::CamelliaCipher>(config, key);
    case shd::Algorithm::RC5_32_12_16:
        return open_mode<Rc5BlockCipher<32, 12, 16>>(config, key);
    case shd::Algorithm::RC5_32_20_16:
        return open_mode<Rc5BlockCipher<32, 20, 16>>(config, key);
    case shd::Algorithm::RC5_64_20_32:
        return open_mode<Rc5BlockCipher<64, 20, 32>>(config, key);
    }
    return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Unsupported chat algorithm" });
}

} // namespace client::adapters::driven
