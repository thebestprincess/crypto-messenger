#include "close_chat_use_case.hpp"
#include "core/ports/driven/event_publisher.hpp"

namespace server::app
{

CloseChatUseCase::CloseChatUseCase(
    ports::driven::ISecretChatRepository& secret_chat_repo,
    ports::driven::IChatConnectionRegistry& connection_registry,
    ports::driven::IEventPublisher& event_publisher,
    ports::driven::ILogger& logger
)
    : secret_chat_repo_(secret_chat_repo)
    , connection_registry_(connection_registry)
    , event_publisher_(event_publisher)
    , logger_(logger)
{}

auto CloseChatUseCase::execute(const ports::driving::CloseChatRequest& cmd)
    -> std::expected<ports::driving::CloseChatResponse, domain::ChatError>
{
    auto result { close_once(cmd) };
    if (!result && result.error() == domain::ChatError::ConcurrentModification)
    {
        result = close_once(cmd);
    }
    if (!result)
    {
        return result;
    }

    const auto detached { connection_registry_.detach_all(cmd.chat_id) };
    if (!detached)
    {
        logger_.error(
            "Failed to clear connections for closed secret chat id={}",
            cmd.chat_id.value()
        );
        return std::unexpected(domain::ChatError::InternalError);
    }

    return result;
}

auto CloseChatUseCase::close_once(const ports::driving::CloseChatRequest& cmd)
    -> std::expected<ports::driving::CloseChatResponse, domain::ChatError>
{
    auto chat_res { secret_chat_repo_.find_by_id(cmd.chat_id) };
    if (!chat_res)
    {
        logger_.error("Failed to load secret chat id={}", cmd.chat_id.value());
        return std::unexpected(domain::ChatError::InternalError);
    }
    if (!*chat_res)
    {
        return std::unexpected(domain::ChatError::ChatNotFound);
    }

    auto& chat { **chat_res };
    const auto expected_state { chat.state() };
    const auto closed { chat.close(cmd.caller) };

    if (!closed)
    {
        switch (closed.error())
        {
        case domain::SecretChatError::UnrelatedCaller:
            return std::unexpected(domain::ChatError::NotAChatMember);
        case domain::SecretChatError::InvalidTransition:
            if (expected_state == domain::SecretChat::State::Closed)
            {
                return ports::driving::CloseChatResponse{};
            }
            return std::unexpected(domain::ChatError::InvalidChatState);
        default:
            return std::unexpected(domain::ChatError::InternalError);
        }
    }
    if (!*closed)
    {
        return std::unexpected(domain::ChatError::InternalError);
    }

    const auto updated { secret_chat_repo_.update(chat, expected_state) };
    if (!updated)
    {
        if (updated.error() == domain::RepoError::Conflict)
        {
            return std::unexpected(domain::ChatError::ConcurrentModification);
        }

        logger_.error("Failed to close secret chat id={}", cmd.chat_id.value());
        return std::unexpected(domain::ChatError::InternalError);
    }

    for (const auto& member : chat.members())
    {
        event_publisher_.publish(ports::driven::Event {
                .recipient = member.id(),
                .payload = ports::driven::ChatClosed {
                    .chat = *chat.id()
                }
            }
        );
    }

    return ports::driving::CloseChatResponse{};
}

} // namespace server::app
