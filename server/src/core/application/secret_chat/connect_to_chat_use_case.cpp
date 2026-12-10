#include "connect_to_chat_use_case.hpp"
#include "core/domain/shared/errors.hpp"

#include <expected>
#include <utility>

namespace server::app
{

ConnectToChatUseCase::ConnectToChatUseCase(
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

auto ConnectToChatUseCase::connect_once(const ports::driving::ConnectToChatRequest& cmd)
    -> std::expected<ports::driving::ConnectToChatResponse, domain::ChatError>
{
    auto key_res { shd::DhPublicKey::create(cmd.dh_public_key) };
    if (!key_res)
    {
        return std::unexpected(domain::ChatError::InvalidDhPublicKey);
    }

    auto chat_res { secret_chat_repo_.find_by_id(cmd.chat) };
    if (!chat_res)
    {
        logger_.error("Failed to load secret chat id={}", cmd.chat.value());
        return std::unexpected(domain::ChatError::InternalError);
    }
    if (!*chat_res)
    {
        return std::unexpected(domain::ChatError::ChatNotFound);
    }

    auto& chat { **chat_res };
    const auto expected_state { chat.state() };
    const auto submitted { chat.submit_dh_key(cmd.caller, std::move(*key_res)) };
    if (!submitted)
    {
        switch (submitted.error())
        {
        case domain::SecretChatError::UnrelatedCaller:
            return std::unexpected(domain::ChatError::NotAChatMember);
        case domain::SecretChatError::AlreadyExists:
            return std::unexpected(domain::ChatError::PublicKeyAlreadySubmitted);
        case domain::SecretChatError::InvalidState:
            return std::unexpected(domain::ChatError::InvalidChatState);
        default:
            return std::unexpected(domain::ChatError::InternalError);
        }
    }

    using State = domain::SecretChat::State;
    const auto state { chat.state() };
    if (state != State::Waiting_for_peer && state != State::Active)
    {
        return std::unexpected(domain::ChatError::InternalError);
    }

    ports::driving::ConnectToChatResponse response {
        state == State::Active
            ? ports::ChatState::CHAT_STATE_ACTIVE
            : ports::ChatState::CHAT_STATE_WAITING_FOR_PEER,
        std::nullopt
    };

    for (const auto& member : chat.members())
    {
        if (member.id() != cmd.caller && member.public_key())
        {
            const auto bytes { member.public_key()->key() };
            response.peer_dh_public_key.emplace(bytes.begin(), bytes.end());
            break;
        }
    }

    if (response.peer_dh_public_key.has_value() != (state == State::Active))
    {
        logger_.error("Inconsistent peer key in secret chat id={}", cmd.chat.value());
        return std::unexpected(domain::ChatError::InternalError);
    }

    if (*submitted)
    {
        const auto saved { secret_chat_repo_.update(chat, expected_state) };
        if (!saved)
        {
            if (saved.error() == domain::RepoError::Conflict)
            {
                return std::unexpected(domain::ChatError::ConcurrentModification);
            }

            logger_.error("Failed to save secret chat id={}", cmd.chat.value());
            return std::unexpected(domain::ChatError::InternalError);
        }

        if (state == State::Active)
        {
            for (const auto& member : chat.members())
            {
                if (member.id() != cmd.caller)
                {
                    event_publisher_.publish(ports::driven::Event {
                        .recipient = member.id(),
                        .payload = ports::driven::PeerJoined {
                            .chat = cmd.chat,
                            .peer_dh_public_key = cmd.dh_public_key
                        }
                    });
                    break;
                }
            }
        }
    }

    const auto connecton_res { connection_registry_.attach(cmd.chat, cmd.caller) };
    if (!connecton_res)
    {
        logger_.error("Failed to attach connection for secret chat id={}", cmd.chat.value());
        return std::unexpected(domain::ChatError::InternalError);
    }

    return response;
}

auto ConnectToChatUseCase::execute(const ports::driving::ConnectToChatRequest& cmd)
    -> std::expected<ports::driving::ConnectToChatResponse, domain::ChatError>
{
    auto result { connect_once(cmd) };
    if (!result && result.error() == domain::ChatError::ConcurrentModification)
    {
        return connect_once(cmd);
    }

    return result;
}

} // namespace server::app
