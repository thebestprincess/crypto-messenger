#ifndef CLIENT_ADAPTERS_DRIVEN_SQLITE_CHAT_DATABASE_HPP
#define CLIENT_ADAPTERS_DRIVEN_SQLITE_CHAT_DATABASE_HPP

#include "core/ports/dto/server_dtos.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace client::adapters::driven
{

[[nodiscard]]
auto initialize_chat_database(
    const std::filesystem::path& data_directory,
    std::string_view login
) -> ports::ServerResult<std::string>;

} // namespace client::adapters::driven

#endif // CLIENT_ADAPTERS_DRIVEN_SQLITE_CHAT_DATABASE_HPP
