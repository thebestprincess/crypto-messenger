#include "local_message.hpp"

#include <utility>

namespace client::domain
{

LocalMessage::LocalMessage(
    shd::MessageId message,
    shd::UserId sender,
    shd::ChatId chat,
    shd::TimestampTz sent_at,
    Payload payload,
    Direction direction
)
    : message_(message)
    , sender_(sender)
    , chat_(chat)
    , sent_at_(sent_at)
    , payload_(std::move(payload))
    , direction_(direction)
{}

auto LocalMessage::create(
    shd::MessageId message,
    shd::UserId sender,
    shd::ChatId chat,
    shd::TimestampTz sent_at,
    Payload payload,
    Direction direction
)
    -> std::expected<LocalMessage, LocalMessageError>
{
    if (const auto validation { validate(sent_at, payload, direction) }; !validation)
    {
        return std::unexpected(validation.error());
    }
    return LocalMessage(message, sender, chat, sent_at, std::move(payload), direction);
}

auto LocalMessage::validate(
    shd::TimestampTz sent_at,
    const Payload& payload,
    Direction direction
) noexcept
    -> std::expected<void, LocalMessageError>
{
    if (sent_at < shd::TimestampTz{})
    {
        return std::unexpected(LocalMessageError::InvalidTimestamp);
    }
    if (sent_at > shd::TimestampTz::now())
    {
        return std::unexpected(LocalMessageError::FutureTimestamp);
    }
    if (direction != Direction::Incoming && direction != Direction::Outgoing)
    {
        return std::unexpected(LocalMessageError::InvalidDirection);
    }
    if (const auto* text { std::get_if<std::string>(&payload) })
    {
        if (text->empty())
        {
            return std::unexpected(LocalMessageError::EmptyText);
        }
    }
    else
    {
        const auto* path { std::get_if<std::filesystem::path>(&payload) };
        if (!path || path->empty()
            || path->native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
        {
            return std::unexpected(LocalMessageError::InvalidFilePath);
        }
    }

    return {};
}

auto LocalMessage::id() const noexcept -> shd::MessageId { return message_; }
auto LocalMessage::sender() const noexcept -> shd::UserId { return sender_; }
auto LocalMessage::chat() const noexcept -> shd::ChatId { return chat_; }
auto LocalMessage::sent_at() const noexcept -> shd::TimestampTz { return sent_at_; }
auto LocalMessage::payload() const noexcept -> const Payload& { return payload_; }
auto LocalMessage::direction() const noexcept -> Direction { return direction_; }

auto LocalMessage::payload_type() const noexcept
    -> PayloadType
{
    return std::holds_alternative<std::string>(payload_) ? PayloadType::Text : PayloadType::File;
}

} // namespace client::domain
