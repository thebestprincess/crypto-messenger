#include "sqlite_chat_database.hpp"

#include "sqlite_migrations.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

#include <format>
#include <iterator>

namespace client::adapters::driven
{
namespace
{

auto profile_filename(std::string_view login)
    -> std::string
{
    std::string filename {"profile-"};
    for (const unsigned char byte : login)
    {
        std::format_to(std::back_inserter(filename), "{:02x}", byte);
    }

    return filename + ".db";
}

} // namespace

auto initialize_chat_database(
    const std::filesystem::path& data_directory,
    std::string_view login
)
    -> ports::ServerResult<std::string>
{
    try
    {
        std::filesystem::create_directories(data_directory);
        const auto path { (data_directory / profile_filename(login)).string() };

        SQLite::Database database(path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 1000);
        database.exec(create_local_chats);
        database.exec(create_local_messages);

        return path;
    }
    catch (const SQLite::Exception&)
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::LocalStorage,
            "Could not open or initialize the local SQLite profile"
        });
    }
    catch (const std::filesystem::filesystem_error&)
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::LocalStorage,
            "Could not create the local profile directory"
        });
    }
}

} // namespace client::adapters::driven
