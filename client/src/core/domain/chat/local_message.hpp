#ifndef CLIENT_DOMAIN_CHAT_LOCAL_MESSAGE_HPP
#define CLIENT_DOMAIN_CHAT_LOCAL_MESSAGE_HPP

#include "shared/ids.hpp"
#include "shared/timestamp.hpp"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <variant>

namespace client::domain
{

enum class LocalMessageError
{
    InvalidTimestamp,
    FutureTimestamp,
    EmptyText,
    InvalidFilePath,
    InvalidDirection,
};

class LocalMessage final
{
public:
    enum class PayloadType : std::uint8_t { Text = 1, File = 2 };
    enum class Direction : std::uint8_t { Incoming = 1, Outgoing = 2 };
    using Payload = std::variant<std::string, std::filesystem::path>;

    [[nodiscard]]
    static auto create(
        shd::MessageId message,
        shd::UserId sender,
        shd::ChatId chat,
        shd::TimestampTz sent_at,
        Payload payload,
        Direction direction
    ) -> std::expected<LocalMessage, LocalMessageError>;

    [[nodiscard]] auto id() const noexcept -> shd::MessageId;
    [[nodiscard]] auto sender() const noexcept -> shd::UserId;
    [[nodiscard]] auto chat() const noexcept -> shd::ChatId;
    [[nodiscard]] auto sent_at() const noexcept -> shd::TimestampTz;
    [[nodiscard]] auto payload_type() const noexcept -> PayloadType;
    [[nodiscard]] auto payload() const noexcept -> const Payload&;
    [[nodiscard]] auto direction() const noexcept -> Direction;

private:
    LocalMessage(
        shd::MessageId message,
        shd::UserId sender,
        shd::ChatId chat,
        shd::TimestampTz sent_at,
        Payload payload,
        Direction direction
    );

    [[nodiscard]]
    static auto validate(shd::TimestampTz sent_at, const Payload& payload, Direction direction) noexcept
        -> std::expected<void, LocalMessageError>;

    shd::MessageId message_;
    shd::UserId sender_;
    shd::ChatId chat_;
    shd::TimestampTz sent_at_;
    Payload payload_;
    Direction direction_;
};

} // namespace client::domain

#endif // CLIENT_DOMAIN_CHAT_LOCAL_MESSAGE_HPP
