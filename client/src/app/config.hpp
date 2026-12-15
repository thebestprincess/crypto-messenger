#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>

namespace client::app
{

struct Config
{
    std::string server_address { "localhost:50051" };
    std::filesystem::path data_directory;
    std::chrono::milliseconds rpc_timeout { 3000 };
    std::chrono::milliseconds stream_ready_timeout { 3000 };
    std::chrono::milliseconds stream_reconnect_delay { 500 };
    std::chrono::milliseconds queue_retry_timeout { 10'000 };
    std::chrono::milliseconds queue_retry_interval { 100 };
    std::chrono::milliseconds delivery_poll_interval { 200 };
    std::size_t file_chunk_bytes { 512 * 1024 };
};

[[nodiscard]] auto load_config(int argc, char** argv, std::filesystem::path default_data_directory) -> Config;

} // namespace client::app
