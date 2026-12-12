#pragma once

#include "shared/ids.hpp"

#include <chrono>
#include <cstddef>
#include <expected>
#include <memory>
#include <variant>
#include <vector>

namespace server::ports::driven
{
struct PeerJoined final
{
    shd::ChatId chat;
    std::vector<std::byte> peer_dh_public_key;
};

struct ChatClosed final
{
    shd::ChatId chat;
};

struct Event
{
    shd::UserId recipient;
    std::variant<PeerJoined, ChatClosed> payload;
};

class IEventPublisher
{
public:
    virtual ~IEventPublisher() = default;
    virtual void publish(Event event) = 0;
};

enum class SubscriptionError
{
    Timeout,
    Closed,
};

class IEventSubscription
{
public:
    virtual ~IEventSubscription() = default;

    [[nodiscard]] virtual auto pop_for(std::chrono::milliseconds timeout)
        -> std::expected<Event, SubscriptionError> = 0;
};

class IEventBus : public IEventPublisher
{
public:
    using Subscription = std::shared_ptr<IEventSubscription>;

    [[nodiscard]] virtual auto subscribe(shd::UserId user) -> Subscription = 0;
    virtual auto unsubscribe(shd::UserId user, const Subscription& subscription) -> void = 0;
};

} // namespace server::ports::driven
