#include "sqlite_local_chat_repository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

#include <cstdint>
#include <utility>

namespace client::adapters::driven
{
namespace
{

using domain::LocalChat;
using Error = ports::driven::LocalChatRepositoryError;

auto read_uint64(const SQLite::Column& column) noexcept
    -> std::optional<std::uint64_t>
{
    if (!column.isInteger())
    {
        return std::nullopt;
    }

    const auto value { column.getInt64() };
    if (value < 0)
    {
        return std::nullopt;
    }
    return static_cast<std::uint64_t>(value);
}

auto fits_sqlite_integer(const LocalChat& chat) noexcept
    -> bool
{
    return std::in_range<std::int64_t>(chat.id().value())
        && std::in_range<std::int64_t>(chat.peer().value())
        && std::in_range<std::int64_t>(chat.unread_count());
}

auto read_chat(const SQLite::Statement& row)
    -> std::expected<LocalChat, Error>
{
    const auto chat_id { read_uint64(row.getColumn(0)) };
    const auto peer_id { read_uint64(row.getColumn(1)) };
    const auto algorithm { shd::algorithm_from_string(row.getColumn(2).getString()) };
    const auto mode { shd::mode_from_string(row.getColumn(3).getString()) };
    const auto padding { shd::padding_from_string(row.getColumn(4).getString()) };
    const auto state { magic_enum::enum_cast<LocalChat::State>(row.getColumn(5).getInt64()) };
    const auto unread_count { read_uint64(row.getColumn(6)) };
    if (!chat_id || !peer_id || !algorithm || !mode || !padding || !state || !unread_count)
    {
        return std::unexpected(Error::InvalidData);
    }

    const auto id { shd::ChatId::create(*chat_id) };
    const auto peer { shd::UserId::create(*peer_id) };
    const auto config { shd::ChatConfig::create(*algorithm, *mode, *padding) };
    if (!id || !peer || !config)
    {
        return std::unexpected(Error::InvalidData);
    }

    auto chat { LocalChat::restore(
        *id,
        *peer,
        *config,
        *state,
        *unread_count,
        row.getColumn(7).getString()
    ) };
    if (!chat)
    {
        return std::unexpected(Error::InvalidData);
    }

    return std::move(*chat);
}

auto bind_values(
    SQLite::Statement& statement,
    int first,
    const LocalChat& chat
)
    -> void
{
    const auto config { chat.config() };
    statement.bind(first, shd::algorithm_to_sv(config.algorithm()).data());
    statement.bind(first + 1, shd::mode_to_sv(config.mode()).data());
    statement.bind(first + 2, shd::padding_to_sv(config.pad()).data());
    statement.bind(first + 3, static_cast<int>(chat.state()));
    statement.bind(first + 4, static_cast<std::int64_t>(chat.unread_count()));
}

auto bind_identity(
    SQLite::Statement& statement,
    const LocalChat& chat
)
    -> void
{
    statement.bind(1, static_cast<std::int64_t>(chat.id().value()));
    statement.bind(2, static_cast<std::int64_t>(chat.peer().value()));
    statement.bind(3, std::string(chat.name()));
}

auto valid_update(
    const LocalChat& previous,
    const LocalChat& chat
) noexcept
    -> bool
{
    const bool was_closed { previous.state() == LocalChat::State::Closed };
    return previous.id() == chat.id()
        && previous.peer() == chat.peer()
        && previous.name() == chat.name()
        && previous.state() <= chat.state()
        && previous.config() == chat.config()
        && (!was_closed || chat.unread_count() == 0 || previous.unread_count() == chat.unread_count());
}

} // namespace

SqliteLocalChatRepository::SqliteLocalChatRepository(const std::string& database_path)
    : db_(database_path, SQLite::OPEN_READWRITE, 1000)
{
    db_.exec("PRAGMA foreign_keys = ON");
}

auto SqliteLocalChatRepository::save(const LocalChat& chat)
    -> std::expected<void, Error>
{
    if (!fits_sqlite_integer(chat))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        SQLite::Transaction transaction(db_);

        SQLite::Statement insert(db_, R"sql(
            INSERT INTO local_chats (
                chat_id, peer_id, name, algorithm, mode, padding, state, unread_count
            )
            VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)
            ON CONFLICT(chat_id) DO NOTHING
        )sql");
        bind_identity(insert, chat);
        bind_values(insert, 4, chat);
        if (insert.exec() == 0)
        {
            return std::unexpected(Error::AlreadyExists);
        }

        transaction.commit();

        return {};
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
}

auto SqliteLocalChatRepository::find_by_id(shd::ChatId id) const
    -> std::expected<std::optional<LocalChat>, Error>
{
    if (!std::in_range<std::int64_t>(id.value()))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        SQLite::Statement select(db_, R"sql(
            SELECT
                chat_id,
                peer_id,
                algorithm,
                mode,
                padding,
                state,
                unread_count,
                name
            FROM local_chats
            WHERE chat_id = ?1
        )sql");
        select.bind(1, static_cast<std::int64_t>(id.value()));
        if (!select.executeStep())
        {
            return std::nullopt;
        }
        return read_chat(select).transform([](LocalChat&& chat)
        {
            return std::optional<LocalChat>(std::move(chat));
        });
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
}

auto SqliteLocalChatRepository::find_all() const
    -> std::expected<std::vector<LocalChat>, Error>
{
    const std::scoped_lock lock(mutex_);
    try
    {
        SQLite::Statement select(db_, R"sql(
            SELECT chat_id, peer_id, algorithm, mode, padding, state, unread_count, name
            FROM local_chats
        )sql");
        std::vector<LocalChat> chats;
        while (select.executeStep())
        {
            auto chat { read_chat(select) };
            if (!chat)
            {
                return std::unexpected(chat.error());
            }
            chats.push_back(std::move(*chat));
        }
        return chats;
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
}

auto SqliteLocalChatRepository::update(
    const LocalChat& previous,
    const LocalChat& chat
)
    -> std::expected<void, Error>
{
    if (!valid_update(previous, chat))
    {
        return std::unexpected(Error::InvalidUpdate);
    }
    if (!fits_sqlite_integer(previous) || !fits_sqlite_integer(chat))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        SQLite::Transaction transaction(db_);
        SQLite::Statement update(db_, R"sql(
            UPDATE local_chats
            SET state = ?9, unread_count = ?10
            WHERE (chat_id, peer_id, name, algorithm, mode, padding, state, unread_count)
                = (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)
        )sql");
        bind_identity(update, previous);
        bind_values(update, 4, previous);
        update.bind(9, static_cast<int>(chat.state()));
        update.bind(10, static_cast<std::int64_t>(chat.unread_count()));
        if (update.exec() == 0)
        {
            return std::unexpected(Error::Conflict);
        }
        transaction.commit();
        return {};
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
}

} // namespace client::adapters::driven
