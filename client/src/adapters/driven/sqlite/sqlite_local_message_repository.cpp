#include "sqlite_local_message_repository.hpp"

#include "core/domain/chat/local_chat.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <sqlite3.h>

#include <cstdint>
#include <limits>
#include <utility>

namespace client::adapters::driven
{
namespace
{

using domain::LocalMessage;
using Error = ports::driven::LocalMessageRepositoryError;

auto read_message(const SQLite::Statement& row)
    -> std::expected<LocalMessage, Error>
{
    const auto chat_id { row.getColumn(0).getInt64() };
    const auto sender_id { row.getColumn(1).getInt64() };
    const auto message_id { row.getColumn(2).getInt64() };
    const auto sent_at { row.getColumn(3).getInt64() };
    const auto type { row.getColumn(4).getInt64() };
    const auto direction { row.getColumn(6).getInt64() };
    if (chat_id <= 0 || sender_id <= 0 || message_id <= 0 || sent_at < 0
        || (type != std::to_underlying(LocalMessage::PayloadType::Text)
            && type != std::to_underlying(LocalMessage::PayloadType::File))
        || (direction != std::to_underlying(LocalMessage::Direction::Incoming)
            && direction != std::to_underlying(LocalMessage::Direction::Outgoing)))
    {
        return std::unexpected(Error::InvalidData);
    }

    auto stored_payload { row.getColumn(5).getString() };
    LocalMessage::Payload payload;
    if (type == std::to_underlying(LocalMessage::PayloadType::Text))
    {
        payload = std::move(stored_payload);
    }
    else
    {
        payload = std::filesystem::path(std::u8string(stored_payload.begin(), stored_payload.end()));
    }

    auto message { LocalMessage::create(
        *shd::MessageId::create(static_cast<std::uint64_t>(message_id)),
        *shd::UserId::create(static_cast<std::uint64_t>(sender_id)),
        *shd::ChatId::create(static_cast<std::uint64_t>(chat_id)),
        shd::TimestampTz::from_epoch_us(static_cast<std::uint64_t>(sent_at)),
        std::move(payload),
        static_cast<LocalMessage::Direction>(direction)
    ) };
    if (!message)
    {
        return std::unexpected(Error::InvalidData);
    }
    return std::move(*message);
}

auto encode_payload(const LocalMessage::Payload& payload)
    -> std::string
{
    if (const auto* text { std::get_if<std::string>(&payload) })
    {
        return *text;
    }
    const auto path { std::get<std::filesystem::path>(payload).u8string() };
    return std::string(reinterpret_cast<const char*>(path.data()), path.size());
}

auto update_chat(
    SQLite::Database& db,
    const LocalMessage& message
)
    -> std::expected<void, Error>
{
    const auto chat_id { static_cast<std::int64_t>(message.chat().value()) };
    const int increment { message.direction() == LocalMessage::Direction::Incoming ? 1 : 0 };
    const int active { static_cast<int>(domain::LocalChat::State::Active) };
    SQLite::Statement update(db, R"sql(
        UPDATE local_chats
        SET unread_count = unread_count + ?1
        WHERE chat_id = ?2 AND state = ?3 AND unread_count <= ?4
    )sql");
    update.bind(1, increment);
    update.bind(2, chat_id);
    update.bind(3, active);
    update.bind(4, std::numeric_limits<std::int64_t>::max() - increment);
    if (update.exec() != 0)
    {
        return {};
    }

    SQLite::Statement select(db, "SELECT state FROM local_chats WHERE chat_id = ?1");
    select.bind(1, chat_id);
    if (!select.executeStep())
    {
        return std::unexpected(Error::ChatNotFound);
    }
    return std::unexpected(select.getColumn(0).getInt() == active
        ? Error::ValueOutOfRange
        : Error::ChatNotActive);
}

} // namespace

SqliteLocalMessageRepository::SqliteLocalMessageRepository(
    const std::string& database_path
)
    : db_(database_path, SQLite::OPEN_READWRITE, 1000)
{
    db_.exec("PRAGMA foreign_keys = ON");
}

auto SqliteLocalMessageRepository::save(const LocalMessage& message)
    -> std::expected<void, Error>
{
    if (!std::in_range<std::int64_t>(message.chat().value())
        || !std::in_range<std::int64_t>(message.sender().value())
        || !std::in_range<std::int64_t>(message.id().value()))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        const auto payload { encode_payload(message.payload()) };
        SQLite::Transaction transaction(db_);
        SQLite::Statement insert(db_, R"sql(
            INSERT INTO local_messages
                (chat_id, sender_id, message_id, sent_at_us, payload_type, payload, direction)
            VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)
            ON CONFLICT (chat_id, sender_id, message_id) DO NOTHING
        )sql");
        insert.bind(1, static_cast<std::int64_t>(message.chat().value()));
        insert.bind(2, static_cast<std::int64_t>(message.sender().value()));
        insert.bind(3, static_cast<std::int64_t>(message.id().value()));
        insert.bind(4, static_cast<std::int64_t>(message.sent_at().to_epoch_us()));
        insert.bind(5, static_cast<int>(message.payload_type()));
        insert.bind(6, payload);
        insert.bind(7, static_cast<int>(message.direction()));
        if (insert.exec() == 0)
        {
            return std::unexpected(Error::AlreadyExists);
        }
        if (const auto updated { update_chat(db_, message) }; !updated)
        {
            return std::unexpected(updated.error());
        }

        transaction.commit();
        return {};
    }
    catch (const SQLite::Exception& error)
    {
        return std::unexpected(error.getExtendedErrorCode() == SQLITE_CONSTRAINT_FOREIGNKEY
            ? Error::ChatNotFound
            : Error::StorageFailure);
    }
    catch (const std::filesystem::filesystem_error&)
    {
        return std::unexpected(Error::InvalidData);
    }
}

auto SqliteLocalMessageRepository::find_by_id(
    shd::ChatId chat,
    shd::UserId sender,
    shd::MessageId id
) const
    -> std::expected<std::optional<LocalMessage>, Error>
{
    if (!std::in_range<std::int64_t>(chat.value())
        || !std::in_range<std::int64_t>(sender.value())
        || !std::in_range<std::int64_t>(id.value()))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        SQLite::Statement select(db_, R"sql(
            SELECT chat_id, sender_id, message_id, sent_at_us, payload_type, payload, direction
            FROM local_messages
            WHERE chat_id = ?1 AND sender_id = ?2 AND message_id = ?3
        )sql");
        select.bind(1, static_cast<std::int64_t>(chat.value()));
        select.bind(2, static_cast<std::int64_t>(sender.value()));
        select.bind(3, static_cast<std::int64_t>(id.value()));
        if (!select.executeStep())
        {
            return std::nullopt;
        }

        return read_message(select).transform([](LocalMessage&& message)
        {
            return std::optional<LocalMessage>(std::move(message));
        });
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
    catch (const std::filesystem::filesystem_error&)
    {
        return std::unexpected(Error::InvalidData);
    }
}

auto SqliteLocalMessageRepository::find_for_chat(shd::ChatId chat) const
    -> std::expected<std::vector<LocalMessage>, Error>
{
    if (!std::in_range<std::int64_t>(chat.value()))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    return query_messages(static_cast<std::int64_t>(chat.value()));
}

auto SqliteLocalMessageRepository::read_for_chat(shd::ChatId chat)
    -> std::expected<std::vector<LocalMessage>, Error>
{
    if (!std::in_range<std::int64_t>(chat.value()))
    {
        return std::unexpected(Error::ValueOutOfRange);
    }

    const std::scoped_lock lock(mutex_);
    try
    {
        const auto id { static_cast<std::int64_t>(chat.value()) };
        SQLite::Transaction transaction(db_);
        SQLite::Statement mark_read(
            db_,
            "UPDATE local_chats SET unread_count = 0 WHERE chat_id = ?1 AND unread_count > 0"
        );
        mark_read.bind(1, id);
        mark_read.exec();
        auto messages { query_messages(id) };
        if (messages)
        {
            transaction.commit();
        }
        return messages;
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
}

auto SqliteLocalMessageRepository::query_messages(std::int64_t chat) const
    -> std::expected<std::vector<LocalMessage>, Error>
{
    try
    {
        SQLite::Statement select(db_, R"sql(
            SELECT
                chat_id,
                sender_id,
                message_id,
                sent_at_us,
                payload_type,
                payload,
                direction
            FROM local_messages
            WHERE chat_id = ?1
            ORDER BY sent_at_us, sender_id, message_id
        )sql");
        select.bind(1, chat);
        std::vector<LocalMessage> messages;
        while (select.executeStep())
        {
            auto message { read_message(select) };
            if (!message)
            {
                return std::unexpected(message.error());
            }
            messages.push_back(std::move(*message));
        }
        return messages;
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(Error::StorageFailure);
    }
    catch (const std::filesystem::filesystem_error&)
    {
        return std::unexpected(Error::InvalidData);
    }
}

} // namespace client::adapters::driven
