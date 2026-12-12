#include "adapters/driven/messaging/in_memory_message_broker.hpp"

#include <utility>

namespace server::adapters::driven
{

auto InMemoryMessageBroker::enqueue(
    shd::UserId recipient,
    shd::EncryptedFragment fragment
)
    -> std::expected<void, ports::driven::BrokerError>
{
    const std::scoped_lock lock { mutex_ };
    if (pending_count_ == max_pending_fragments)
    {
        return std::unexpected(ports::driven::BrokerError::Full);
    }

    const auto [it, inserted] { pending_by_recipient_.try_emplace(recipient) };
    try
    {
        it->second.fragments.push_back(std::move(fragment));
    }
    catch (...)
    {
        if (inserted)
        {
            pending_by_recipient_.erase(it);
        }
        throw;
    }
    ++pending_count_;
    return {};
}

auto InMemoryMessageBroker::claim_next(shd::UserId recipient)
    -> std::optional<shd::EncryptedFragment>
{
    const std::scoped_lock lock { mutex_ };
    const auto it { pending_by_recipient_.find(recipient) };
    if (it == pending_by_recipient_.end() || it->second.front_claimed)
    {
        return std::nullopt;
    }

    auto fragment { it->second.fragments.front() };
    it->second.front_claimed = true;
    return fragment;
}

auto InMemoryMessageBroker::acknowledge(
    shd::UserId recipient,
    const ports::driven::FragmentId& id
)
    -> bool
{
    const std::scoped_lock lock { mutex_ };
    const auto it { pending_by_recipient_.find(recipient) };
    if (it == pending_by_recipient_.end() || !it->second.front_claimed)
    {
        return false;
    }

    auto& queue { it->second };
    const auto& fragment { queue.fragments.front() };
    if (fragment.chat_id() != id.chat_id || fragment.sender_id() != id.sender_id
        || fragment.message_id() != id.message_id || fragment.chunk_index() != id.chunk_index)
    {
        return false;
    }

    queue.fragments.pop_front();
    --pending_count_;
    if (queue.fragments.empty())
    {
        pending_by_recipient_.erase(it);
    }
    else
    {
        queue.front_claimed = false;
    }
    return true;
}

auto InMemoryMessageBroker::release(shd::UserId recipient)
    -> void
{
    const std::scoped_lock lock { mutex_ };
    const auto it { pending_by_recipient_.find(recipient) };
    if (it != pending_by_recipient_.end())
    {
        it->second.front_claimed = false;
    }
}

} // namespace server::adapters::driven
