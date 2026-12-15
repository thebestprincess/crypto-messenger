#include "send_fragment_use_case.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace server::app
{
SendFragmentUseCase::SendFragmentUseCase(
    ports::driven::ISecretChatRepository& chat_repo,
    ports::driven::IMessageBroker& broker,
    ports::driven::IChatConnectionRegistry& connections,
    std::mutex& chat_delivery_mutex
)
    : chat_repo_(chat_repo)
    , broker_(broker)
    , connections_(connections)
    , chat_delivery_mutex_(chat_delivery_mutex)
{}

auto SendFragmentUseCase::execute(const ports::driving::SendFragmentCommand& cmd)
    -> std::expected<void, domain::MessageError>
{
    using Error = domain::MessageError;

    if (!shd::EncryptedFragment::valid_metadata(
            cmd.payload_type, cmd.chunk_index, cmd.is_last_chunk, cmd.file_name)
        || cmd.ciphertext.empty()
        || cmd.ciphertext.size() > shd::EncryptedFragment::max_payload_bytes)
    {
        return std::unexpected(Error::InvalidFragment);
    }

    const auto found { chat_repo_.find_by_id(cmd.chat_id) };
    if (!found)
    {
        return std::unexpected(Error::InternalError);
    }
    if (!*found)
    {
        return std::unexpected(Error::ChatNotFound);
    }

    const auto& chat { **found };
    const auto members { chat.members() };

    if (std::ranges::find(members, cmd.caller, &domain::SecretChatMember::id)
        == members.end())
    {
        return std::unexpected(Error::NotAChatMember);
    }
    if (chat.state() != domain::SecretChat::State::Active)
    {
        return std::unexpected(Error::ChatNotActive);
    }

    const auto peer {
        std::ranges::find_if(
            members,
            [&](const auto& member)
            {
                return member.id() != cmd.caller;
            }
    )};
    if (peer == members.end())
    {
        return std::unexpected(Error::InternalError);
    }

    const auto config { chat.config() };
    if (!shd::EncryptedFragment::valid_ciphertext_size(
            config, cmd.is_last_chunk, cmd.ciphertext.size(), cmd.plaintext_size))
    {
        return std::unexpected(Error::InvalidFragment);
    }

    const auto iv_size {
        (cmd.chunk_index == 0)
            ? shd::get_iv_size_bytes(config.algorithm(), config.mode())
            : 0UZ
    };
    if (cmd.iv.has_value() != (iv_size != 0))
    {
        return std::unexpected(Error::InvalidIv);
    }

    std::optional<shd::InitializationVector> iv;
    if (cmd.iv)
    {
        auto parsed_iv { shd::InitializationVector::from_bytes(*cmd.iv, iv_size) };
        if (!parsed_iv)
        {
            return std::unexpected(Error::InvalidIv);
        }
        iv = std::move(*parsed_iv);
    }

    auto fragment { shd::EncryptedFragment::create(
        cmd.message_id,
        cmd.caller,
        cmd.chat_id,
        shd::TimestampTz::now(),
        std::move(iv),
        cmd.chunk_index,
        cmd.is_last_chunk,
        cmd.payload_type,
        std::vector<std::byte>(cmd.ciphertext.begin(), cmd.ciphertext.end()),
        cmd.file_name ? std::optional<std::string>{std::in_place, *cmd.file_name} : std::nullopt,
        cmd.plaintext_size
    )};
    if (!fragment)
    {
        return std::unexpected(Error::InvalidFragment);
    }

    const std::scoped_lock lock { chat_delivery_mutex_ };

    const auto sender_attached { connections_.is_attached(cmd.chat_id, cmd.caller) };
    const auto peer_attached { connections_.is_attached(cmd.chat_id, peer->id()) };
    if (!sender_attached || !peer_attached)
    {
        return std::unexpected(Error::InternalError);
    }
    if (!*sender_attached)
    {
        return std::unexpected(Error::SenderDisconnected);
    }
    if (!*peer_attached)
    {
        return std::unexpected(Error::PeerDisconnected);
    }

    const auto queued { broker_.enqueue(peer->id(), std::move(*fragment)) };
    if (!queued)
    {
        if (queued.error() == ports::driven::BrokerError::Cancelled)
        {
            return std::unexpected(Error::TransferCancelled);
        }
        if (queued.error() == ports::driven::BrokerError::Full)
        {
            return std::unexpected(Error::BrokerFull);
        }
        return std::unexpected(Error::BrokerUnavailable);
    }

    return {};
}

} // namespace server::app
