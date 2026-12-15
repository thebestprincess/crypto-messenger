#ifndef CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_MESSAGE_REPOSITORY_HPP
#define CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_MESSAGE_REPOSITORY_HPP

#include "core/ports/driven/local_message_repository.hpp"

#include <SQLiteCpp/Database.h>

#include <mutex>
#include <string>

namespace client::adapters::driven
{

class SqliteLocalMessageRepository final : public ports::driven::ILocalMessageRepository
{
public:
    explicit SqliteLocalMessageRepository(const std::string& database_path);

    [[nodiscard]] auto save(const domain::LocalMessage& message)
        -> std::expected<void, ports::driven::LocalMessageRepositoryError> override;

    [[nodiscard]] auto find_by_id(shd::ChatId chat, shd::UserId sender, shd::MessageId id) const
        -> std::expected<std::optional<domain::LocalMessage>, ports::driven::LocalMessageRepositoryError> override;

    [[nodiscard]] auto find_for_chat(shd::ChatId chat) const
        -> std::expected<std::vector<domain::LocalMessage>, ports::driven::LocalMessageRepositoryError> override;

    [[nodiscard]] auto read_for_chat(shd::ChatId chat)
        -> std::expected<std::vector<domain::LocalMessage>, ports::driven::LocalMessageRepositoryError> override;

private:
    [[nodiscard]] auto query_messages(std::int64_t chat) const
        -> std::expected<std::vector<domain::LocalMessage>, ports::driven::LocalMessageRepositoryError>;

    mutable std::mutex mutex_;
    SQLite::Database db_;
};

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_SQLITE_LOCAL_MESSAGE_REPOSITORY_HPP
