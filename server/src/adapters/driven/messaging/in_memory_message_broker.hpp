#pragma once

#include "core/ports/driven/message_broker.hpp"

#include <cstddef>
#include <deque>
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
    void release(shd::UserId recipient) override;

private:
    static constexpr std::size_t max_pending_fragments { 32UZ };

    struct RecipientQueue
    {
        std::deque<shd::EncryptedFragment> fragments;
        bool front_claimed { false };
    };

    std::mutex mutex_;
    std::unordered_map<shd::UserId, RecipientQueue> pending_by_recipient_;
    std::size_t pending_count_ { 0UZ };
};

} // namespace server::adapters::driven
