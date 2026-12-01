#include "spdlog_logger.hpp"

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <string_view>

namespace server::adapters::driven
{

SpdlogLogger::SpdlogLogger(
    std::string_view log_file_path,
    bool debug_mode
)
{
    auto console_sink { std::make_shared<spdlog::sinks::stdout_color_sink_mt>() };
    auto file_sink { std::make_shared<spdlog::sinks::rotating_file_sink_mt> (
        std::string(log_file_path), 1024 * 1024 * 5, 3
    )};

    // Format: [time] [level] [thread id] message
    console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [t:%t] %v");
    file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [t:%t] %v");

    std::vector<spdlog::sink_ptr> sinks{console_sink, file_sink};
    auto logger = std::make_shared<spdlog::logger>("app", sinks.begin(), sinks.end());

    logger->set_level(debug_mode ? spdlog::level::debug : spdlog::level::info);
    logger->flush_on(spdlog::level::warn); // imidiate flush on errors

    spdlog::set_default_logger(logger);
}

void SpdlogLogger::log_info(std::string_view msg)
{
    spdlog::info("{}", msg);
}

void SpdlogLogger::log_error(std::string_view msg)
{
    spdlog::error("{}", msg);
}

} // namespace server::adapters::driven
