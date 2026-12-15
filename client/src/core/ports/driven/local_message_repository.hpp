#ifndef CLIENT_PORTS_DRIVEN_LOCAL_MESSAGE_REPOSITORY_HPP
#define CLIENT_PORTS_DRIVEN_LOCAL_MESSAGE_REPOSITORY_HPP

#include "core/domain/chat/local_message.hpp"

#include <expected>
#include <optional>
#include <vector>

namespace client::ports::driven
{

enum class LocalMessageRepositoryError
{
    AlreadyExists,
    ChatNotFound,
    ChatNotActive,
    ValueOutOfRange,
    InvalidData,
    StorageFailure,
};

class ILocalMessageRepository
{
public:
    virtual ~ILocalMessageRepository() = default;

    // Append the message and update the chat's history and unread count atomically.
    [[nodiscard]] virtual auto save(const domain::LocalMessage& message)
        -> std::expected<void, LocalMessageRepositoryError> = 0;

    [[nodiscard]] virtual auto find_by_id(shd::ChatId chat, shd::UserId sender, shd::MessageId id) const
        -> std::expected<std::optional<domain::LocalMessage>, LocalMessageRepositoryError> = 0;

    [[nodiscard]] virtual auto find_for_chat(shd::ChatId chat) const
        -> std::expected<std::vector<domain::LocalMessage>, LocalMessageRepositoryError> = 0;

    // Load the displayed history and clear its unread count in one transaction.
    [[nodiscard]] virtual auto read_for_chat(shd::ChatId chat)
        -> std::expected<std::vector<domain::LocalMessage>, LocalMessageRepositoryError> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_PORTS_DRIVEN_LOCAL_MESSAGE_REPOSITORY_HPP
