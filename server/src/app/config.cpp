#include "config.hpp"

#include "shared/json_config.hpp"

#include <charconv>
#include <cstdlib>

namespace server::app
{
namespace
{

auto required_environment(const char* name) -> std::string
{
    if (const auto* value { std::getenv(name) }; value && *value) return value;
    throw std::invalid_argument(std::string{"Set the environment variable "} + name);
}

auto quote_connection_value(std::string_view value) -> std::string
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

auto load_config(int argc, char** argv) -> Config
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
    if (const auto* host { std::getenv("RABBITMQ_HOST") }; host && *host) rabbit.host = host;
    if (const auto* user { std::getenv("RABBITMQ_DEFAULT_USER") }; user && *user) rabbit.user = user;
    if (const auto* vhost { std::getenv("RABBITMQ_DEFAULT_VHOST") }; vhost && *vhost) rabbit.vhost = vhost;
    if (const auto* port { std::getenv("RABBITMQ_PORT") })
    {
        const auto* end { port + std::string_view{port}.size() };
        const auto parsed { std::from_chars(port, end, rabbit.port) };
        if (parsed.ec != std::errc{} || parsed.ptr != end || rabbit.port < 1 || rabbit.port > 65535)
        {
            throw std::invalid_argument("Invalid RABBITMQ_PORT");
        }
    }

    rabbit.password = required_environment("RABBITMQ_DEFAULT_PASS");
    result.jwt_secret = required_environment("MESSENGER_JWT_SECRET");
    return result;
}

} // namespace server::app
