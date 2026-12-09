#include "encrypted_fragment.hpp"

namespace shd
{
EncryptedFragment::EncryptedFragment(
    MessageId message_id,
    UserId sender_id,
    ChatId chat_id,
    TimestampTz timestamp,
    std::optional<InitializationVector> iv,
    std::uint32_t chunk_index,
    bool is_last_chunk,
    PayloadType payload_type,
    std::vector<std::byte> payload
) noexcept
    : message_id_(message_id)
    , sender_id_(sender_id)
    , chat_id_(chat_id)
    , timestamp_(timestamp)
    , iv_(std::move(iv))
    , chunk_index_(chunk_index)
    , is_last_chunk_(is_last_chunk)
    , payload_type_(payload_type)
    , payload_(std::move(payload))
{}

auto EncryptedFragment::create(
    MessageId message_id,
    UserId sender_id,
    ChatId chat_id,
    TimestampTz timestamp,
    std::optional<InitializationVector> iv,
    std::uint32_t chunk_index,
    bool is_last_chunk,
    PayloadType payload_type,
    std::vector<std::byte> payload
) noexcept
    -> std::expected<EncryptedFragment, FragmentError>
{
    if (payload.empty())
    {
        return std::unexpected(FragmentError::EmptyPayload);
    }
    if (payload.size() > max_payload_bytes)
    {
        return std::unexpected(FragmentError::PayloadTooLarge);
    }

    return EncryptedFragment(
        message_id,
        sender_id,
        chat_id,
        timestamp,
        std::move(iv),
        chunk_index,
        is_last_chunk,
        payload_type,
        std::move(payload)
    );
}

auto EncryptedFragment::message_id() const noexcept
    -> MessageId
{
    return message_id_;
}

auto EncryptedFragment::sender_id() const noexcept
    -> UserId
{
    return sender_id_;
}

auto EncryptedFragment::chat_id() const noexcept
    -> ChatId
{
    return chat_id_;
}

auto EncryptedFragment::timestamp() const noexcept
    -> TimestampTz
{
    return timestamp_;
}

auto EncryptedFragment::iv() const noexcept
    -> const std::optional<InitializationVector>&
{
    return iv_;
}

auto EncryptedFragment::chunk_index() const noexcept
    -> std::uint32_t
{
    return chunk_index_;
}
auto EncryptedFragment::is_last_chunk() const noexcept
    -> bool
{
    return is_last_chunk_;
}

auto EncryptedFragment::payload_type() const noexcept
    -> PayloadType
{
    return payload_type_;
}

auto EncryptedFragment::payload() const noexcept
    -> std::span<const std::byte>
{
    return payload_;
}

auto EncryptedFragment::take_payload() && noexcept
    -> std::vector<std::byte>
{
    return std::move(payload_);
}

} // namespace shd
