#ifndef CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_CHAT_REPOSITORY_HPP
#define CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_CHAT_REPOSITORY_HPP

#include "core/ports/driven/local_chat_repository.hpp"

#include <SQLiteCpp/Database.h>

#include <mutex>
#include <string>

namespace client::adapters::driven
{

class SqliteLocalChatRepository final : public ports::driven::ILocalChatRepository
{
public:
    explicit SqliteLocalChatRepository(const std::string& database_path);

    [[nodiscard]] auto save(const domain::LocalChat& chat)
        -> std::expected<void, ports::driven::LocalChatRepositoryError> override;

    [[nodiscard]] auto find_by_id(shd::ChatId id) const
        -> std::expected<std::optional<domain::LocalChat>, ports::driven::LocalChatRepositoryError> override;

    [[nodiscard]] auto find_all() const
        -> std::expected<std::vector<domain::LocalChat>, ports::driven::LocalChatRepositoryError> override;

    [[nodiscard]] auto update(
        const domain::LocalChat& previous,
        const domain::LocalChat& chat
    ) -> std::expected<void, ports::driven::LocalChatRepositoryError> override;

private:
    mutable std::mutex mutex_;
    SQLite::Database db_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_CHAT_REPOSITORY_HPP
