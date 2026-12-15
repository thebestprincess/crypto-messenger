#include "encrypted_fragment.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace shd
{
auto EncryptedFragment::valid_file_name(std::string_view name) noexcept
    -> bool
{
    return !name.empty() && name.size() <= 255 && name != "." && name != ".."
        && std::ranges::none_of(
            name,
            [](unsigned char ch)
            {
                return ch < 32 || ch == 127 || ch == '/' || ch == '\\';
            }
        );
}

auto EncryptedFragment::valid_metadata(
    PayloadType type,
    std::uint32_t index,
    bool is_last,
    std::optional<std::string_view> file_name
) noexcept
    -> bool
{
    switch (type)
    {
    case PayloadType::Text:
        return index == 0 && is_last && !file_name;
    case PayloadType::File:
        return (is_last || index < std::numeric_limits<std::uint32_t>::max())
            && (index == 0 ? file_name && valid_file_name(*file_name) : !file_name);
    }
    return false;
}

auto EncryptedFragment::valid_ciphertext_size(
    ChatConfig config,
    bool last,
    std::size_t ciphertext_size,
    std::optional<std::uint32_t> plaintext_size
) noexcept
    -> bool
{
    const auto block_size { get_block_size_bytes(config.algorithm()) };
    if (ciphertext_size == 0 || ciphertext_size > max_payload_bytes
        || ((!last || config.pad() != Padding::None) && ciphertext_size % block_size != 0)
        || plaintext_size.has_value() != (last && config.pad() == Padding::Zeros))
    {
        return false;
    }

    return !plaintext_size || (*plaintext_size < ciphertext_size && ciphertext_size - *plaintext_size <= block_size);
}

EncryptedFragment::EncryptedFragment(
    MessageId message_id,
    UserId sender_id,
    ChatId chat_id,
    TimestampTz timestamp,
    std::optional<InitializationVector> iv,
    std::uint32_t chunk_index,
    bool is_last_chunk,
    PayloadType payload_type,
    std::vector<std::byte> payload,
    std::optional<std::string> file_name,
    std::optional<std::uint32_t> plaintext_size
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
    , file_name_(std::move(file_name))
    , plaintext_size_(plaintext_size)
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
    std::vector<std::byte> payload,
    std::optional<std::string> file_name,
    std::optional<std::uint32_t> plaintext_size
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

    if (!valid_metadata(payload_type, chunk_index, is_last_chunk, file_name)
        || (plaintext_size && (!is_last_chunk || *plaintext_size >= payload.size())))
    {
        return std::unexpected(FragmentError::InvalidMetadata);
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
        std::move(payload),
        std::move(file_name),
        plaintext_size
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

auto EncryptedFragment::file_name() const noexcept -> const std::optional<std::string>&
{
    return file_name_;
}

auto EncryptedFragment::plaintext_size() const noexcept -> std::optional<std::uint32_t>
{
    return plaintext_size_;
}

auto EncryptedFragment::take_payload() && noexcept
    -> std::vector<std::byte>
{
    return std::move(payload_);
}

} // namespace shd
