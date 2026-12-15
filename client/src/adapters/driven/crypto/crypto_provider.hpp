#pragma once

#include "core/ports/driven/crypto_provider.hpp"

namespace client::adapters::driven
{

class CryptoProvider final : public ports::driven::ICryptoProvider
{
public:
    [[nodiscard]]
    auto open(
        shd::ChatConfig config,
        std::span<const std::byte> key
    ) const -> ports::ServerResult<std::unique_ptr<ports::driven::IMessageCipher>> override;
};

} // namespace client::adapters::driven
