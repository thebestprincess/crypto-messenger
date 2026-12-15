#pragma once

#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"
#include "shared/encrypted_fragment.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>

namespace server::ports::driving
{

struct SendFragmentCommand
{
    shd::UserId caller;
    shd::ChatId chat_id;
    shd::MessageId message_id;
    std::uint32_t chunk_index;
    bool is_last_chunk;
    shd::EncryptedFragment::PayloadType payload_type;
    std::optional<std::span<const std::byte>> iv;
    std::span<const std::byte> ciphertext;
    std::optional<std::string_view> file_name;
    std::optional<std::uint32_t> plaintext_size {};
};

class ISendFragment
{
public:
    virtual ~ISendFragment() = default;

    [[nodiscard]]
    virtual auto execute(const SendFragmentCommand& cmd)
        -> std::expected<void, domain::MessageError> = 0;
};

} // namespace server::ports::driving
