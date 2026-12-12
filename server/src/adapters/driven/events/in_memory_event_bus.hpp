#pragma once

#include "core/ports/driven/event_publisher.hpp"
#include "subscription_queue.hpp"

#include <memory>
#include <mutex>
#include <unordered_map>

namespace server::adapters::driven
{

class InMemoryEventBus final : public ports::driven::IEventBus
{
public:
    [[nodiscard]]
    auto subscribe(shd::UserId user) -> Subscription override;
    auto unsubscribe(shd::UserId user, const Subscription& subscription) -> void override;
    auto publish(ports::driven::Event event) -> void override;

private:
    using Queue = SubscriptionQueue<32>;

    std::mutex mutex_{};
    std::unordered_map<shd::UserId, std::shared_ptr<Queue>> subscriptions_{};
};

} // namespace server::adapters::driven
