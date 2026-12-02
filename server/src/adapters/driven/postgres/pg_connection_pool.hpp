#ifndef SERVER_ADAPTERS_DRIVEN_PG_CONNECTION_POOL_HPP
#define SERVER_ADAPTERS_DRIVEN_PG_CONNECTION_POOL_HPP

#include <pqxx/pqxx>

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <string_view>

namespace server::adapters::driven
{

enum class PgConnectionPoolError : std::uint8_t
{
    AcquisitionAfterStop,
    ConnectionCreationFailed,
};

class PgConnectionPool final
{
public:
    using connection_type = pqxx::connection;
    using unique_conn_type = std::unique_ptr<connection_type>;
    using shared_conn_type = std::shared_ptr<connection_type>;

private:
    struct State
    {
        std::mutex mtx{};
        std::condition_variable cv{};
        std::queue<unique_conn_type> pool{};
        std::string connection_string{};
        bool stop { false };
    };

    std::shared_ptr<State> state_ { std::make_shared<State>() };
    std::size_t pool_size_ { 10UZ };

public:
    explicit PgConnectionPool(
        std::string_view connection_string,
        std::size_t pool_size = 10UZ
    );
    ~PgConnectionPool();

    PgConnectionPool(const PgConnectionPool&) = delete;
    auto operator=(const PgConnectionPool&) -> PgConnectionPool& = delete;
    PgConnectionPool(PgConnectionPool&&) = delete;
    auto operator=(PgConnectionPool&&) -> PgConnectionPool& = delete;

    [[nodiscard]] auto acquire()
        -> std::expected<shared_conn_type, PgConnectionPoolError>;

    auto stop() noexcept -> void;

private:
    [[nodiscard]] static auto make_connection(std::string_view conn_str)
        -> std::expected<unique_conn_type, PgConnectionPoolError>;
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_PG_CONNECTION_POOL_HPP
