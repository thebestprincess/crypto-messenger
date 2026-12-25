#pragma once

#include "core/support/fixtures.hpp"

namespace client::test
{

using PayloadType = shd::EncryptedFragment::PayloadType;

inline auto message_iv()
    -> shd::InitializationVector
{
    const std::array<std::byte, 16> bytes {std::byte{1}};
    return shd::InitializationVector::from_bytes(bytes, bytes.size()).value();
}

inline auto fragment(
    PayloadType type = PayloadType::Text,
    std::uint32_t index = 0,
    bool last = true
)
    -> shd::EncryptedFragment
{
    return shd::EncryptedFragment::create(message_id, peer_id, chat_id, shd::TimestampTz{},
        index == 0 ? std::optional{message_iv()} : std::nullopt, index, last, type,
        std::vector<std::byte>(16, std::byte{7}),
        type == PayloadType::File && index == 0 ? std::optional<std::string>{"file.bin"} : std::nullopt).value();
}

} // namespace client::test
