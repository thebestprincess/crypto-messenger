#pragma once

#include "adapters/driven/rabbitmq/rabbitmq_message_broker.hpp"

#include <chrono>
#include <cstddef>
#include <string>

namespace server::app
{

struct Config
{
    std::string listen_address { "0.0.0.0:50051" };
    std::string log_path { "logs/server.log" };
    std::string postgres_connection;
    std::size_t postgres_pool_size { 10 };
    std::string jwt_secret;
    std::chrono::seconds jwt_ttl { std::chrono::hours{24} };
    std::chrono::milliseconds event_poll_interval { 250 };
    adapters::driven::RabbitMqMessageBroker::Config rabbitmq;
};

[[nodiscard]] auto load_config(int argc, char** argv) -> Config;

} // namespace server::app
