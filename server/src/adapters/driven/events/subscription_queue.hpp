#ifndef SERVER_ADAPTERS_DRIVEN_SUBSCRIPTION_QUEUE_HPP
#define SERVER_ADAPTERS_DRIVEN_SUBSCRIPTION_QUEUE_HPP

#include "core/ports/driven/event_publisher.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <expected>
#include <mutex>
#include <utility>

namespace server::adapters::driven
{

enum class PushResult
{
    Enqueued,
    Full,
    Closed,
};

template<std::size_t Capacity = 10>
class SubscriptionQueue final : public ports::driven::IEventSubscription
{
    using Event = ports::driven::Event;
    using SubscriptionError = ports::driven::SubscriptionError;

public:
    static_assert(Capacity > 0);

private:
    std::deque<Event> event_q_{};
    std::condition_variable ready_{};
    bool closed_ { false };
    std::mutex mtx_{};

public:
    [[nodiscard]]
    auto try_push(Event event)
        -> PushResult
    {
        {
            std::scoped_lock lock(mtx_);

            if (closed_)
            {
                return PushResult::Closed;
            }
            if (event_q_.size() == Capacity)
            {
                return PushResult::Full;
            }

            event_q_.push_back(std::move(event));
        }
        ready_.notify_one();
        return PushResult::Enqueued;
    }

    [[nodiscard]]
    auto pop_for(std::chrono::milliseconds timeout)
        -> std::expected<Event, SubscriptionError> override
    {
        std::unique_lock lock(mtx_);

        const bool ready {
            ready_.wait_for(
                lock,
                timeout,
                [this]() { return closed_ || !event_q_.empty(); }
        )};

        if (!ready)
        {
            return std::unexpected(SubscriptionError::Timeout);
        }
        if (closed_)
        {
            return std::unexpected(SubscriptionError::Closed);
        }

        Event event { std::move(event_q_.front()) };
        event_q_.pop_front();
        return event;
    }

    void close()
    {
        {
            std::scoped_lock lock(mtx_);
            closed_ = true;
            event_q_.clear();
        }
        ready_.notify_all();
    }
};

} // namespace server::adapters::driven

#endif // SERVER_ADAPTERS_DRIVEN_SUBSCRIPTION_QUEUE_HPP
