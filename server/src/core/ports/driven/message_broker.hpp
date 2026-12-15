#pragma once

#include "shared/encrypted_fragment.hpp"
#include "shared/transfer_id.hpp"

#include <cstdint>
#include <expected>
#include <optional>

namespace server::ports::driven
{

enum class BrokerError
{
    Full,
    Unavailable,
    Cancelled,
};

enum class CancelTransferError
{
    NotFound,
    Finished
};

enum class FileDeliveryState
{
    Pending,
    Delivered,
    Cancelled,
    Disconnected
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

    [[nodiscard]] virtual auto cancel_file(
        const shd::TransferId& id,
        shd::UserId recipient,
        bool by_sender
    ) -> std::expected<void, CancelTransferError> = 0;

    virtual auto cancel_files_for_disconnect(
        shd::ChatId chat,
        shd::UserId user
    ) -> void = 0;

    [[nodiscard]] virtual auto file_delivery(const shd::TransferId& id)
        -> std::optional<FileDeliveryState> = 0;

    [[nodiscard]] virtual auto claim_cancellation(shd::UserId user)
        -> std::optional<shd::TransferCancelled> = 0;

    [[nodiscard]]
    virtual auto acknowledge_cancellation(
        shd::UserId user,
        const shd::TransferId& id
    ) -> bool = 0;

    virtual void release(shd::UserId recipient) = 0;
};

} // namespace server::ports::driven
