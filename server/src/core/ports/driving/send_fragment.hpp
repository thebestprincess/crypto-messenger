#pragma once

#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

namespace server::ports::driving
{

struct SendFragmentCommand
{
    shd::UserId caller;
    shd::ChatId chat_id;
    shd::MessageId message_id;
    std::uint32_t chunk_index;
    bool is_last_chunk;
    std::optional<std::span<const std::byte>> iv;
    std::span<const std::byte> ciphertext;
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
