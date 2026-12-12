#include "in_memory_event_bus.hpp"

#include <utility>

namespace server::adapters::driven
{

auto InMemoryEventBus::subscribe(shd::UserId user)
    -> Subscription
{
    const std::scoped_lock lock { mutex_ };

    const auto [it, inserted] { subscriptions_.try_emplace(user, std::make_shared<Queue>())};
    if (!inserted)
    {
        return {};
    }

    return it->second;
}

void InMemoryEventBus::unsubscribe(
    shd::UserId user,
    const Subscription& subscription
)
{
    std::shared_ptr<Queue> queue;
    {
        const std::scoped_lock lock { mutex_ };
        const auto it { subscriptions_.find(user) };
        if (it == subscriptions_.end() || it->second != subscription)
        {
            return;
        }
        queue = std::move(it->second);
        subscriptions_.erase(it);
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
