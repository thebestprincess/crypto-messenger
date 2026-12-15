#include "config.hpp"

#include "shared/encrypted_fragment.hpp"
#include "shared/json_config.hpp"

#include <optional>
#include <utility>

namespace client::app
{

auto load_config(
    int argc,
    char** argv,
    std::filesystem::path default_data_directory
)
    -> Config
{
    std::optional<std::filesystem::path> config_path;
    std::optional<std::filesystem::path> data_override;
    for (int index { 1 }; index < argc; ++index)
    {
        const std::string_view arg { argv[index] };
        if (arg == "--config" && !config_path && index + 1 < argc)
        {
            config_path.emplace(argv[++index]);
        }
        else if (!arg.starts_with('-') && !arg.empty() && !data_override)
        {
            data_override.emplace(arg);
        }
        else
        {
            throw std::invalid_argument("Usage: client [--config FILE] [DATA_DIRECTORY]");
        }
    }

    const auto values(config_path ? shd::config::read(*config_path) : nlohmann::json::object());
    using shd::config::integer;
    using shd::config::text;
    Config result;
    result.server_address = text(values, "server_address", result.server_address);
    result.data_directory = text(values, "data_directory", default_data_directory.string());
    if (data_override) result.data_directory = std::move(*data_override);

    result.rpc_timeout = std::chrono::milliseconds{
        integer(values, "rpc_timeout_ms", result.rpc_timeout.count(), 1, 60'000)
    };
    result.stream_ready_timeout = std::chrono::milliseconds{
        integer(values, "stream_ready_timeout_ms", result.stream_ready_timeout.count(), 1, 60'000)
    };
    result.stream_reconnect_delay = std::chrono::milliseconds{
        integer(values, "stream_reconnect_delay_ms", result.stream_reconnect_delay.count(), 1, 60'000)
    };
    result.queue_retry_timeout = std::chrono::milliseconds{
        integer(values, "queue_retry_timeout_ms", result.queue_retry_timeout.count(), 1, 60'000)
    };
    result.queue_retry_interval = std::chrono::milliseconds{
        integer(values, "queue_retry_interval_ms", result.queue_retry_interval.count(), 1, result.queue_retry_timeout.count())
    };
    if (result.queue_retry_interval > result.queue_retry_timeout)
    {
        throw std::invalid_argument("queue_retry_interval_ms must not exceed queue_retry_timeout_ms");
    }
    result.delivery_poll_interval = std::chrono::milliseconds{
        integer(values, "delivery_poll_interval_ms", result.delivery_poll_interval.count(), 1, 60'000)
    };

    constexpr auto block_alignment { shd::get_block_size_bytes(shd::Algorithm::Camellia128) };
    result.file_chunk_bytes = integer(values, "file_chunk_bytes", result.file_chunk_bytes,
        block_alignment, shd::EncryptedFragment::max_payload_bytes - block_alignment);
    if (result.file_chunk_bytes % block_alignment != 0)
    {
        throw std::invalid_argument("file_chunk_bytes must be a multiple of 16");
    }
    return result;
}

} // namespace client::app
