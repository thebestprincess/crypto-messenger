#ifndef CLIENT_PORTS_DRIVEN_EVENT_STREAM_HPP
#define CLIENT_PORTS_DRIVEN_EVENT_STREAM_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <memory>

namespace client::ports::driven
{

struct EventStreamCallbacks
{
    // False ends this RPC so an unacknowledged fragment can be delivered again.
    std::function<bool(const ServerEvent&)> on_event;
    std::function<void(const domain::ServerError&)> on_error;
};

class ISubscribeEvents
{
public:
    virtual ~ISubscribeEvents() = default;

    [[nodiscard]] virtual auto subscribe_events(
        const shd::SessionToken& token,
        EventStreamCallbacks callbacks
    ) -> ServerResult<std::unique_ptr<IEventSubscription>> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_PORTS_DRIVEN_EVENT_STREAM_HPP
