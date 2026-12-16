#include "config.hpp"

#include "shared/json_config.hpp"

#include <charconv>
#include <cstdlib>
#include <map>
#include <optional>

namespace server::app
{
namespace
{

using Dotenv = std::map<std::string, std::string, std::less<>>;

auto trim(std::string_view value)
    -> std::string_view
{
    constexpr std::string_view whitespace { " \t\r" };
    const auto first { value.find_first_not_of(whitespace) };
    if (first == std::string_view::npos) return {};
    return value.substr(first, value.find_last_not_of(whitespace) - first + 1);
}

auto dotenv_value(std::string_view value, std::size_t line_number)
    -> std::string
{
    if (value.empty() || value.front() == '#') return {};
    const auto quote { value.front() };
    if (quote == '\'' || quote == '"')
    {
        std::string result;
        for (auto index { 1UZ }; index < value.size(); ++index)
        {
            const auto ch { value[index] };
            if (ch == quote)
            {
                const auto rest { trim(value.substr(index + 1)) };
                if (rest.empty() || rest.starts_with('#')) return result;
                break;
            }
            if (quote == '"' && ch == '\\' && index + 1 < value.size()
                && (value[index + 1] == quote || value[index + 1] == '\\'))
            {
                ++index;
            }
            result.push_back(value[index]);
        }
        throw std::invalid_argument("Invalid quoted value in .env at line " + std::to_string(line_number));
    }

    for (auto comment { value.find('#') }; comment != std::string_view::npos; comment = value.find('#', comment + 1))
    {
        if (value[comment - 1] == ' ' || value[comment - 1] == '\t')
        {
            return std::string{trim(value.substr(0, comment))};
        }
    }
    return std::string{value};
}

auto read_dotenv()
    -> Dotenv
{
    const std::filesystem::path path { ".env" };
    if (!std::filesystem::exists(path)) return {};

    std::ifstream input { path };
    if (!input) throw std::invalid_argument("Cannot open .env");

    Dotenv result;
    std::string line;
    std::size_t line_number {};
    while (std::getline(input, line))
    {
        ++line_number;
        auto entry { trim(line) };
        if (entry.empty() || entry.starts_with('#')) continue;
        if (entry.starts_with("export ") || entry.starts_with("export\t"))
        {
            entry = trim(entry.substr(7));
        }
        const auto separator { entry.find('=') };
        const auto key { trim(entry.substr(0, separator)) };
        if (separator == std::string_view::npos || key.empty())
        {
            throw std::invalid_argument("Expected NAME=value in .env at line " + std::to_string(line_number));
        }
        result.insert_or_assign(std::string{key}, dotenv_value(trim(entry.substr(separator + 1)), line_number));
    }
    if (!input.eof()) throw std::invalid_argument("Cannot read .env");
    return result;
}

auto environment_value(const Dotenv& dotenv, const char* name, const char* alias = nullptr)
    -> std::optional<std::string_view>
{
    if (const auto* value { std::getenv(name) }) return value;
    if (alias)
    {
        if (const auto* value { std::getenv(alias) }) return value;
    }
    if (const auto item { dotenv.find(name) }; item != dotenv.end()) return item->second;
    if (alias)
    {
        if (const auto item { dotenv.find(alias) }; item != dotenv.end()) return item->second;
    }
    return std::nullopt;
}

auto required_environment(const Dotenv& dotenv, const char* name)
    -> std::string
{
    if (const auto value { environment_value(dotenv, name) }; value && !value->empty())
    {
        return std::string{*value};
    }
    throw std::invalid_argument(std::string{"Set "} + name + " in .env or in the environment");
}

auto quote_connection_value(std::string_view value)
    -> std::string
{
    std::string quoted { "'" };
    for (const char ch : value)
    {
        if (ch == '\'' || ch == '\\') quoted.push_back('\\');
        quoted.push_back(ch);
    }
    quoted.push_back('\'');
    return quoted;
}

} // namespace

auto load_config(int argc, char** argv)
    -> Config
{
    auto values(nlohmann::json::object());
    if (argc != 1)
    {
        if (argc != 3 || std::string_view{argv[1]} != "--config")
        {
            throw std::invalid_argument("Usage: server [--config FILE]");
        }
        values = shd::config::read(argv[2]);
    }

    const auto dotenv { read_dotenv() };
    using shd::config::integer;
    using shd::config::text;
    Config result;
    result.listen_address = text(values, "listen_address", result.listen_address);
    result.log_path = text(values, "log_path", result.log_path);
    result.postgres_connection =
        "host=" + quote_connection_value(text(values, "postgres_host", "localhost"))
        + " port=" + std::to_string(integer(values, "postgres_port", 5432, 1, 65535))
        + " dbname=" + quote_connection_value(text(values, "postgres_database", "messenger"))
        + " user=" + quote_connection_value(text(values, "postgres_user", "app"));
    if (const auto password { environment_value(dotenv, "PGPASSWORD", "POSTGRES_PASSWORD") })
    {
        result.postgres_connection += " password=" + quote_connection_value(*password);
    }
    result.postgres_pool_size = integer(values, "postgres_pool_size", result.postgres_pool_size, 1, 1024);
    result.jwt_ttl = std::chrono::seconds{integer(values, "jwt_ttl_seconds", result.jwt_ttl.count(), 1, 31'536'000)};
    result.event_poll_interval = std::chrono::milliseconds{
        integer(values, "event_poll_ms", result.event_poll_interval.count(), 1, 60'000)};

    auto& rabbit { result.rabbitmq };
    rabbit.host = text(values, "rabbitmq_host", rabbit.host);
    rabbit.port = static_cast<int>(integer(values, "rabbitmq_port", rabbit.port, 1, 65535));
    rabbit.user = text(values, "rabbitmq_user", rabbit.user);
    rabbit.vhost = text(values, "rabbitmq_vhost", rabbit.vhost);
    rabbit.rpc_timeout = std::chrono::milliseconds{
        integer(values, "rabbitmq_rpc_timeout_ms", rabbit.rpc_timeout.count(), 1, 60'000)};
    rabbit.handshake_timeout = std::chrono::milliseconds{
        integer(values, "rabbitmq_handshake_timeout_ms", rabbit.handshake_timeout.count(), 1, 60'000)};
    rabbit.reconnect_delay = std::chrono::milliseconds{
        integer(values, "rabbitmq_reconnect_delay_ms", rabbit.reconnect_delay.count(), 1, 60'000)};
    if (const auto host { environment_value(dotenv, "RABBITMQ_HOST") }; host && !host->empty()) rabbit.host = *host;
    if (const auto user { environment_value(dotenv, "RABBITMQ_DEFAULT_USER") }; user && !user->empty()) rabbit.user = *user;
    if (const auto vhost { environment_value(dotenv, "RABBITMQ_DEFAULT_VHOST") }; vhost && !vhost->empty()) rabbit.vhost = *vhost;
    if (const auto port { environment_value(dotenv, "RABBITMQ_PORT") })
    {
        const auto* end { port->data() + port->size() };
        const auto parsed { std::from_chars(port->data(), end, rabbit.port) };
        if (parsed.ec != std::errc{} || parsed.ptr != end || rabbit.port < 1 || rabbit.port > 65535)
        {
            throw std::invalid_argument("Invalid RABBITMQ_PORT");
        }
    }

    rabbit.password = required_environment(dotenv, "RABBITMQ_DEFAULT_PASS");
    result.jwt_secret = required_environment(dotenv, "MESSENGER_JWT_SECRET");
    return result;
}

} // namespace server::app
