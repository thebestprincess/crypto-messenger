#pragma once

#include "shared/chat_config.hpp"
#include "shared/dh_public_key.hpp"
#include "shared/secure_buffer.hpp"

#include <array>
#include <cstddef>
#include <span>

namespace client::domain
{

class DhService final
{
public:
    static constexpr std::size_t private_key_size { 32UZ };
    using PublicKey = std::array<std::byte, shd::DhPublicKey::key_size>;

    struct KeyPair final
    {
        PublicKey public_key;
        shd::SecureBuffer private_key;
    };

    DhService() = delete;

    [[nodiscard]] static auto generate_key_pair() -> KeyPair;

    [[nodiscard]] static auto evaluate_secret(
        const shd::SecureBuffer& private_key,
        std::span<const std::byte> peer_public_key
    ) -> shd::SecureBuffer;

    [[nodiscard]] static auto get_key(
        const shd::SecureBuffer& shared_secret,
        shd::Algorithm algorithm
    ) -> shd::SecureBuffer;
};

} // namespace client::domain
