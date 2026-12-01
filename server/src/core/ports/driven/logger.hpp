#ifndef SERVER_PORTS_DRIVEN_LOGGER_HPP
#define SERVER_PORTS_DRIVEN_LOGGER_HPP

#include <format>

namespace server::ports::driven
{

class ILogger
{
public:
    virtual ~ILogger() = default;

    template <typename... Args>
    void info(
        std::format_string<Args...> fmt,
        Args&&... args
    )
    {
        log_info(std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void error(
        std::format_string<Args...> fmt,
        Args&&... args
    )
    {
        log_error(std::format(fmt, std::forward<Args>(args)...));
    }
protected:
    virtual void log_info(std::string_view msg) = 0;
    virtual void log_error(std::string_view msg) = 0;
};

} // server::ports::driven

#endif // SERVER_PORTS_DRIVEN_LOGGER_HPP
