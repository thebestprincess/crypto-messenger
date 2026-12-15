#pragma once

#include "core/ports/driven/message_broker.hpp"

#include <cstddef>
#include <deque>
#include <map>
#include <mutex>
#include <unordered_map>

namespace server::adapters::driven
{

class InMemoryMessageBroker final : public ports::driven::IMessageBroker
{
public:
    [[nodiscard]] auto enqueue(shd::UserId recipient, shd::EncryptedFragment fragment)
        -> std::expected<void, ports::driven::BrokerError> override;

    [[nodiscard]] auto claim_next(shd::UserId recipient)
        -> std::optional<shd::EncryptedFragment> override;

    [[nodiscard]] auto acknowledge(shd::UserId recipient, const ports::driven::FragmentId& id)
        -> bool override;

    [[nodiscard]] auto cancel_file(const shd::TransferId& id, shd::UserId recipient, bool by_sender)
        -> std::expected<void, ports::driven::CancelTransferError> override;

    void cancel_files_for_disconnect(shd::ChatId chat, shd::UserId user) override;

    [[nodiscard]] auto file_delivery(const shd::TransferId& id)
        -> std::optional<ports::driven::FileDeliveryState> override;

    [[nodiscard]] auto claim_cancellation(shd::UserId user) -> std::optional<shd::TransferCancelled> override;

    [[nodiscard]] auto acknowledge_cancellation(shd::UserId user, const shd::TransferId& id) -> bool override;

    void release(shd::UserId recipient) override;

private:
    static constexpr std::size_t max_pending_fragments { 32UZ };

    struct RecipientQueue
    {
        std::deque<shd::EncryptedFragment> fragments;
        bool front_claimed { false };
    };

    enum class Notice { None, Pending, Claimed };

    struct FileTransfer
    {
        shd::UserId recipient;
        std::optional<std::uint32_t> final_acknowledged {};
        bool cancelled {};
        bool disconnected {};
        Notice sender_notice { Notice::None };
        Notice recipient_notice { Notice::None };
    };

    void cancel(const shd::TransferId& id, FileTransfer& transfer, bool notify_sender, bool notify_recipient);

    std::mutex mutex_;
    std::unordered_map<shd::UserId, RecipientQueue> pending_by_recipient_;
    std::map<shd::TransferId, FileTransfer> files_;
    std::size_t pending_count_ { 0UZ };
    std::size_t cancellation_count_ {};
};

} // namespace server::adapters::driven
