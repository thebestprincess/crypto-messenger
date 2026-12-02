#include "pg_connection_pool.hpp"

#include <exception>
#include <stdexcept>
#include <utility>

namespace server::adapters::driven
{

PgConnectionPool::PgConnectionPool(
    std::string_view connection_string,
    const std::size_t pool_size
)
    : pool_size_(pool_size)
{
    if (pool_size_ == 0UZ)
    {
        throw std::invalid_argument("PgConnectionPool pool_size must be greater than zero");
    }

    state_->connection_string.assign(connection_string);

    for (auto i { 0UZ }; i < pool_size_; ++i)
    {
        auto conn_res { make_connection(state_->connection_string) };
        if (!conn_res)
        {
            stop();
            throw std::runtime_error("Failed to initialize PostgreSQL connection pool");
        }
        state_->pool.push(std::move(*conn_res));
    }
}

PgConnectionPool::~PgConnectionPool()
{
    stop();
}

auto PgConnectionPool::stop() noexcept
    -> void
{
    std::unique_lock lock(state_->mtx);

    if (state_->stop)
    {
        return;
    }

    state_->stop = true;
    state_->cv.notify_all();

    while (!state_->pool.empty())
    {
        auto cx_uptr { std::move(state_->pool.front()) };
        state_->pool.pop();

        cx_uptr.reset();
    }
}

auto PgConnectionPool::acquire()
    -> std::expected<shared_conn_type, PgConnectionPoolError>
{
    unique_conn_type cx_uptr{};

    {
        std::unique_lock lock(state_->mtx);

        state_->cv.wait(
            lock,
            [this]() { return !state_->pool.empty() || state_->stop; }
        );

        if (state_->stop)
        {
            return std::unexpected(PgConnectionPoolError::AcquisitionAfterStop);
        }

        cx_uptr = std::move(state_->pool.front());
        state_->pool.pop();
    }

    if (!cx_uptr || !cx_uptr->is_open())
    {
        auto recreated { make_connection(state_->connection_string) };
        if (!recreated)
        {
            std::unique_lock lock(state_->mtx);
            if (!state_->stop)
            {
                state_->pool.push(nullptr);
                state_->cv.notify_one();
            }
            return std::unexpected(recreated.error());
        }
        cx_uptr = std::move(*recreated);
    }

    auto state_keepalive { state_ };

    return shared_conn_type(
        cx_uptr.release(),
        [state_keepalive = std::move(state_keepalive)](connection_type* cx) noexcept
        {
            if (!cx)
            {
                return;
            }

            auto returned { unique_conn_type(cx) };
            std::unique_lock lock(state_keepalive->mtx);

            if (state_keepalive->stop || !returned->is_open())
            {
                returned.reset();
                state_keepalive->pool.push(nullptr);
                state_keepalive->cv.notify_one();
                return;
            }

            state_keepalive->pool.push(std::move(returned));
            state_keepalive->cv.notify_one();
        }
    );
}

auto PgConnectionPool::make_connection(const std::string_view conn_str)
    -> std::expected<unique_conn_type, PgConnectionPoolError>
{
    try
    {
        auto conn { std::make_unique<connection_type>(std::string(conn_str)) };
        if (!conn->is_open())
        {
            return std::unexpected(PgConnectionPoolError::ConnectionCreationFailed);
        }
        return conn;
    }
    catch (const pqxx::failure&)
    {
        return std::unexpected(PgConnectionPoolError::ConnectionCreationFailed);
    }
    catch (const std::exception& e)
    {
        return std::unexpected(PgConnectionPoolError::ConnectionCreationFailed);
    }
}

} // namespace server::adapters::driven
