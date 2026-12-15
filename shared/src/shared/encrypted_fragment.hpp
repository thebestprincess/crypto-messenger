#ifndef SHARED_ENCRYPTED_FRAGMENT_HPP
#define SHARED_ENCRYPTED_FRAGMENT_HPP

#include "chat_config.hpp"
#include "ids.hpp"
#include "iv.hpp"
#include "timestamp.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace shd
{

enum class FragmentError : std::uint8_t
{
    InvalidMessageId,
    InvalidSenderId,
    InvalidChatId,
    EmptyPayload,
    PayloadTooLarge,
    IvRequired,
    IvSizeMismatch,
    InvalidMetadata,
};

[[nodiscard]]
constexpr auto error_message(FragmentError err) noexcept
    -> std::string_view
{
    switch (err)
    {
        case FragmentError::InvalidMessageId:
            return "MessageId must be greater than 0.";
        case FragmentError::InvalidSenderId:
            return "SenderId must be greater than 0.";
        case FragmentError::InvalidChatId:
            return "ChatId must be greater than 0.";
        case FragmentError::EmptyPayload:
            return "Encrypted payload cannot be empty.";
        case FragmentError::PayloadTooLarge:
            return "Encrypted payload exceeds maximum size.";
        case FragmentError::IvRequired:
            return "IV is required for the selected cipher mode.";
        case FragmentError::IvSizeMismatch:
            return "IV length does not match cipher config.";
        case FragmentError::InvalidMetadata:
            return "Invalid fragment type, index, or file name.";
    }
    return "Invalid encrypted fragment.";
}

class EncryptedFragment final
{
public:
    enum class PayloadType : std::uint8_t
    {
        File,
        Text
    };

    static constexpr std::size_t max_payload_bytes { 2UZ * 1024UZ * 1024UZ }; // 2 MiB

    [[nodiscard]] static auto valid_file_name(std::string_view name) noexcept -> bool;

    [[nodiscard]]
    static auto valid_metadata(
        PayloadType type, std::uint32_t index, bool is_last,
        std::optional<std::string_view> file_name
    ) noexcept -> bool;

    [[nodiscard]]
    static auto valid_ciphertext_size(
        ChatConfig config,
        bool last,
        std::size_t ciphertext_size,
        std::optional<std::uint32_t> plaintext_size
    ) noexcept -> bool;

private:
    MessageId message_id_;
    UserId sender_id_;
    ChatId chat_id_;
    TimestampTz timestamp_;
    std::optional<InitializationVector> iv_; // iv is empty in Mode::ECB
    std::uint32_t chunk_index_ { 0U };
    bool is_last_chunk_ { true };
    PayloadType payload_type_ { PayloadType::Text };
    std::vector<std::byte> payload_{};
    std::optional<std::string> file_name_;
    std::optional<std::uint32_t> plaintext_size_;

    EncryptedFragment(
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
    ) noexcept;

public:
    [[nodiscard]]
    static auto create(
        MessageId message_id,
        UserId sender_id,
        ChatId chat_id,
        TimestampTz timestamp,
        std::optional<InitializationVector> iv,
        std::uint32_t chunk_index,
        bool is_last_chunk,
        PayloadType payload_type,
        std::vector<std::byte> payload,
        std::optional<std::string> file_name = {},
        std::optional<std::uint32_t> plaintext_size = {}
    ) noexcept -> std::expected<EncryptedFragment, FragmentError>;

    [[nodiscard]] auto message_id() const noexcept -> MessageId;
    [[nodiscard]] auto sender_id() const noexcept -> UserId;
    [[nodiscard]] auto chat_id() const noexcept -> ChatId;
    [[nodiscard]] auto timestamp() const noexcept -> TimestampTz;
    [[nodiscard]] auto iv() const noexcept -> const std::optional<InitializationVector>&;
    [[nodiscard]] auto chunk_index() const noexcept -> std::uint32_t;
    [[nodiscard]] auto is_last_chunk() const noexcept -> bool;
    [[nodiscard]] auto payload_type() const noexcept -> PayloadType;
    [[nodiscard]] auto payload() const noexcept -> std::span<const std::byte>;
    [[nodiscard]] auto file_name() const noexcept -> const std::optional<std::string>&;
    [[nodiscard]] auto plaintext_size() const noexcept -> std::optional<std::uint32_t>;

    [[nodiscard]] auto take_payload() && noexcept -> std::vector<std::byte>;
};

} // namespace shd

#endif // SHARED_ENCRYPTED_FRAGMENT_HPP
