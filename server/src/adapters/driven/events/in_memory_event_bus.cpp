#include "in_memory_event_bus.hpp"

#include <utility>

namespace server::adapters::driven
{

auto InMemoryEventBus::subscribe(shd::UserId user)
    -> std::shared_ptr<Queue>
{
    const std::scoped_lock lock { mutex_ };

    const auto [it, inserted] { subscriptions_.try_emplace(user, std::make_shared<Queue>())};
    if (!inserted)
    {
        return {};
    }

    return it->second;
}

auto InMemoryEventBus::unsubscribe(
    shd::UserId user,
    const std::shared_ptr<Queue>& queue
)
    -> void
{
    {
        const std::scoped_lock lock { mutex_ };
        const auto it { subscriptions_.find(user) };
        if (it != subscriptions_.end() && it->second == queue)
        {
            subscriptions_.erase(it);
        }
    }

    queue->close();
}

auto InMemoryEventBus::publish(
    ports::driven::Event event
)
    -> void
{
    std::shared_ptr<Queue> queue;
    {
        const std::scoped_lock lock { mutex_ };
        const auto it { subscriptions_.find(event.recipient) };
        if (it == subscriptions_.end())
        {
            return;
        }

        queue = it->second;
    }

    if (queue->try_push(std::move(event)) == PushResult::Full)
    {
        queue->close();
    }
}

} // namespace server::adapters::driven
