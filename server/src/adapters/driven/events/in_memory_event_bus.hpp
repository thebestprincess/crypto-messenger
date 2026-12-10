#pragma once

#include "core/ports/driven/event_publisher.hpp"
#include "subscription_queue.hpp"

#include <memory>
#include <mutex>
#include <unordered_map>

namespace server::adapters::driven
{

class InMemoryEventBus final : public ports::driven::IEventPublisher
{
public:
    using Queue = SubscriptionQueue<ports::driven::Event, 32>;

    [[nodiscard]]
    auto subscribe(shd::UserId user) -> std::shared_ptr<Queue>;
    auto unsubscribe(shd::UserId user, const std::shared_ptr<Queue>& queue) -> void;
    auto publish(ports::driven::Event event) -> void override;

private:
    std::mutex mutex_{};
    std::unordered_map<shd::UserId, std::shared_ptr<Queue>> subscriptions_{};
};

} // namespace server::adapters::driven
