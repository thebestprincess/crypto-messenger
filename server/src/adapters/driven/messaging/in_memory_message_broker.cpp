#include "adapters/driven/messaging/in_memory_message_broker.hpp"

#include <tuple>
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
    const shd::TransferId id { fragment.chat_id(), fragment.sender_id(), fragment.message_id() };
    const bool is_file { fragment.payload_type() == shd::EncryptedFragment::PayloadType::File };
    auto file { files_.find(id) };
    if (file != files_.end() && file->second.cancelled)
    {
        return std::unexpected(ports::driven::BrokerError::Cancelled);
    }
    if (pending_count_ == max_pending_fragments)
    {
        return std::unexpected(ports::driven::BrokerError::Full);
    }

    const auto [it, inserted] { pending_by_recipient_.try_emplace(recipient) };
    bool new_file {};
    try
    {
        if (is_file && file == files_.end())
        {
            std::tie(file, new_file) = files_.try_emplace(id, FileTransfer{.recipient = recipient});
        }
        it->second.fragments.push_back(std::move(fragment));
    }
    catch (...)
    {
        if (inserted)
        {
            pending_by_recipient_.erase(it);
        }
        if (new_file)
        {
            files_.erase(file);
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
    const auto file { files_.find({ id.chat_id, id.sender_id, id.message_id }) };
    if (file != files_.end() && file->second.recipient == recipient
        && (file->second.cancelled || file->second.final_acknowledged == id.chunk_index))
    {
        return true;
    }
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

    if (file != files_.end() && fragment.is_last_chunk())
    {
        file->second.final_acknowledged = id.chunk_index;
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

auto InMemoryMessageBroker::cancel_file(
    const shd::TransferId& id,
    shd::UserId recipient,
    bool by_sender
)
    -> std::expected<void, ports::driven::CancelTransferError>
{
    using ports::driven::CancelTransferError;
    const std::scoped_lock lock { mutex_ };
    auto found { files_.find(id) };
    if (found == files_.end())
    {
        if (!by_sender)
        {
            return std::unexpected(CancelTransferError::NotFound);
        }
        found = files_.try_emplace(id, FileTransfer{.recipient = recipient}).first;
    }
    auto& transfer { found->second };
    if (transfer.recipient != recipient)
    {
        return std::unexpected(CancelTransferError::NotFound);
    }
    if (transfer.cancelled)
    {
        return {};
    }
    if (transfer.final_acknowledged)
    {
        return std::unexpected(CancelTransferError::Finished);
    }

    cancel(id, transfer, !by_sender, by_sender);
    return {};
}

void InMemoryMessageBroker::cancel(
    const shd::TransferId& id,
	 FileTransfer& transfer,
	 bool notify_sender,
	 bool notify_recipient
)
{
    transfer.cancelled = true;
    if (notify_sender)
    {
        transfer.sender_notice = Notice::Pending;
        ++cancellation_count_;
    }
    if (notify_recipient)
    {
        transfer.recipient_notice = Notice::Pending;
        ++cancellation_count_;
    }
    const auto position { pending_by_recipient_.find(transfer.recipient) };
    if (position != pending_by_recipient_.end())
    {
        auto& queue { position->second };
        const auto matches = [&id](const shd::EncryptedFragment& fragment)
        {
            return fragment.chat_id() == id.chat && fragment.sender_id() == id.sender
                && fragment.message_id() == id.message;
        };
        if (!queue.fragments.empty() && matches(queue.fragments.front()))
        {
            queue.front_claimed = false;
        }
        pending_count_ -= std::erase_if(queue.fragments, matches);
        if (queue.fragments.empty())
        {
            pending_by_recipient_.erase(position);
        }
    }
}

void InMemoryMessageBroker::cancel_files_for_disconnect(
    shd::ChatId chat,
    shd::UserId user
)
{
    const std::scoped_lock lock { mutex_ };
    for (auto& [id, file] : files_)
    {
        if (id.chat == chat && (id.sender == user || file.recipient == user)
            && !file.cancelled && !file.final_acknowledged)
        {
            file.disconnected = true;
            cancel(id, file, true, true);
        }
    }
}

auto InMemoryMessageBroker::file_delivery(const shd::TransferId& id)
    -> std::optional<ports::driven::FileDeliveryState>
{
    using enum ports::driven::FileDeliveryState;
    const std::scoped_lock lock { mutex_ };
    const auto found { files_.find(id) };
    if (found == files_.end()) return std::nullopt;
    const auto& file { found->second };
    if (file.disconnected) return Disconnected;
    if (file.cancelled) return Cancelled;
    if (file.final_acknowledged) return Delivered;
    return Pending;
}

auto InMemoryMessageBroker::claim_cancellation(shd::UserId user)
    -> std::optional<shd::TransferCancelled>
{
    const std::scoped_lock lock { mutex_ };
    if (cancellation_count_ == 0)
    {
        return std::nullopt;
    }
    for (auto& [id, file] : files_)
    {
        auto& notice { id.sender == user ? file.sender_notice : file.recipient_notice };
        if ((id.sender == user || file.recipient == user) && notice == Notice::Pending)
        {
            notice = Notice::Claimed;
            return shd::TransferCancelled { id, id.sender != user, file.disconnected };
        }
    }
    return std::nullopt;
}

auto InMemoryMessageBroker::acknowledge_cancellation(
    shd::UserId user,
    const shd::TransferId& id
)
    -> bool
{
    const std::scoped_lock lock { mutex_ };
    const auto file { files_.find(id) };
    if (file == files_.end() || !file->second.cancelled
        || (id.sender != user && file->second.recipient != user))
    {
        return false;
    }

    auto& notice { id.sender == user ? file->second.sender_notice : file->second.recipient_notice };
    if (notice == Notice::Claimed)
    {
        --cancellation_count_;
        notice = Notice::None;
    }
    return notice == Notice::None;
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
    if (cancellation_count_ != 0)
    {
        for (auto& [id, file] : files_)
        {
            auto& notice { id.sender == recipient ? file.sender_notice : file.recipient_notice };
            if ((id.sender == recipient || file.recipient == recipient) && notice == Notice::Claimed)
            {
                notice = Notice::Pending;
            }
        }
    }
}

} // namespace server::adapters::driven
