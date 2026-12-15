#pragma once

#include "core/ports/dto/server_dtos.hpp"
#include "shared/chat_config.hpp"
#include "shared/iv.hpp"

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace client::ports::driven
{

struct CipherChunk
{
    std::vector<std::byte> bytes;
    std::optional<shd::InitializationVector> next_state;
};

class IMessageCipher
{
public:
    virtual ~IMessageCipher() = default;

    [[nodiscard]] virtual auto encrypt(
        std::span<const std::byte> plaintext,
        const std::optional<shd::InitializationVector>& state,
        bool last
    ) -> ServerResult<CipherChunk> = 0;

    [[nodiscard]] virtual auto decrypt(
        std::span<const std::byte> ciphertext,
        const std::optional<shd::InitializationVector>& state,
        bool last,
        std::optional<std::uint32_t> plaintext_size = {}
    ) -> ServerResult<CipherChunk> = 0;
};

class ICryptoProvider
{
public:
    virtual ~ICryptoProvider() = default;

    [[nodiscard]] virtual auto open(shd::ChatConfig config, std::span<const std::byte> key)
        const -> ServerResult<std::unique_ptr<IMessageCipher>> = 0;
};

} // namespace client::ports::driven
