#pragma once

#include "shared/encrypted_fragment.hpp"

#include <cstdint>
#include <expected>
#include <optional>

namespace server::ports::driven
{

enum class BrokerError
{
    Full,
    Unavailable,
};

struct FragmentId
{
    shd::ChatId chat_id;
    shd::UserId sender_id;
    shd::MessageId message_id;
    std::uint32_t chunk_index;
};

class IMessageBroker
{
public:
    virtual ~IMessageBroker() = default;

    [[nodiscard]]
    virtual auto enqueue(shd::UserId recipient, shd::EncryptedFragment fragment)
        -> std::expected<void, BrokerError> = 0;

    [[nodiscard]] virtual auto claim_next(shd::UserId recipient)
        -> std::optional<shd::EncryptedFragment> = 0;

    [[nodiscard]] virtual auto acknowledge(shd::UserId recipient, const FragmentId& id)
        -> bool = 0;

    virtual void release(shd::UserId recipient) = 0;
};

} // namespace server::ports::driven
