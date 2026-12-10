#pragma once

#include "shared/ids.hpp"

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

} // namespace server::ports::driven
