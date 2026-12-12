#ifndef CLIENT_PORTS_DRIVEN_LOCAL_CHAT_REPOSITORY_HPP
#define CLIENT_PORTS_DRIVEN_LOCAL_CHAT_REPOSITORY_HPP

#include "core/domain/chat/local_chat.hpp"

#include <expected>
#include <optional>
#include <vector>

namespace client::ports::driven
{

enum class LocalChatRepositoryError
{
    AlreadyExists,
    Conflict,
    InvalidUpdate,
    InvalidData,
    StorageFailure,
    ValueOutOfRange,
};

class ILocalChatRepository
{
public:
    virtual ~ILocalChatRepository() = default;

    [[nodiscard]] virtual auto save(const domain::LocalChat& chat)
        -> std::expected<void, LocalChatRepositoryError> = 0;

    [[nodiscard]] virtual auto find_by_id(shd::ChatId id) const
        -> std::expected<std::optional<domain::LocalChat>, LocalChatRepositoryError> = 0;

    [[nodiscard]] virtual auto find_all() const
        -> std::expected<std::vector<domain::LocalChat>, LocalChatRepositoryError> = 0;

    // Apply the changes only if the stored row still matches the previous snapshot.
    [[nodiscard]] virtual auto update(
        const domain::LocalChat& previous,
        const domain::LocalChat& chat
    ) -> std::expected<void, LocalChatRepositoryError> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_PORTS_DRIVEN_LOCAL_CHAT_REPOSITORY_HPP
