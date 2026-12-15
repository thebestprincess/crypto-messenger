#include "cancel_transfer_use_case.hpp"

#include <algorithm>

namespace server::app
{

CancelTransferUseCase::CancelTransferUseCase(
    ports::driven::ISecretChatRepository& chats,
    ports::driven::IMessageBroker& broker
)
    : chats_(chats)
    , broker_(broker)
{}

auto CancelTransferUseCase::execute(const ports::driving::CancelTransferCommand& command)
    -> std::expected<void, domain::MessageError>
{
    using domain::MessageError;
    const auto chat { chats_.find_by_id(command.chat) };
    if (!chat)
    {
        return std::unexpected(MessageError::InternalError);
    }
    if (!*chat)
    {
        return std::unexpected(MessageError::ChatNotFound);
    }

    const auto members { (**chat).members() };
    if (std::ranges::find(members, command.caller, &domain::SecretChatMember::id) == members.end())
    {
        return std::unexpected(MessageError::NotAChatMember);
    }

    const auto peer { std::ranges::find_if(members, [&command](const auto& member)
    {
        return member.id() != command.caller;
    }) };
    if (peer == members.end())
    {
        return std::unexpected(MessageError::InternalError);
    }

    const auto sender { command.sender.value_or(command.caller) };
    const bool by_sender { sender == command.caller };
    if (!by_sender && sender != peer->id())
    {
        return std::unexpected(MessageError::NotAChatMember);
    }

    const auto cancelled {
        broker_.cancel_file(
            {command.chat, sender, command.message},
            by_sender ? peer->id() : command.caller, by_sender
        )
    };
    if (!cancelled)
    {
        return std::unexpected(cancelled.error() == ports::driven::CancelTransferError::Finished
            ? MessageError::TransferFinished : MessageError::TransferNotFound);
    }
    return {};
}

} // namespace server::app
