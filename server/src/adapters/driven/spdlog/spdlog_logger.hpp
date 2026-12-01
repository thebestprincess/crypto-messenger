#ifndef SERVER_ADAPTERS_DRIVEN_SPDLOG_LOGGER_HPP
#define SERVER_ADAPTERS_DRIVEN_SPDLOG_LOGGER_HPP

#include "core/ports/driven/logger.hpp"

namespace server::adapters::driven
{

class SpdlogLogger final : public ports::driven::ILogger
{
public:
    SpdlogLogger(
        std::string_view log_file_path,
        bool debug_mode
    );

protected:
    void log_info(std::string_view msg) override;
    void log_error(std::string_view msg) override;
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_SPDLOG_LOGGER_HPP
