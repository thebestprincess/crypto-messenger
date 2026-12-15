#ifndef CLIENT_CORE_PORTS_DRIVING_EVENT_STREAM_HPP
#define CLIENT_CORE_PORTS_DRIVING_EVENT_STREAM_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <memory>

namespace client::ports::driving
{

class ISubscribeEvents
{
public:
    virtual ~ISubscribeEvents() = default;

    [[nodiscard]]
    virtual auto execute(
        const shd::SessionToken& token,
        EventCallbacks callbacks
    ) -> ServerResult<std::unique_ptr<IEventSubscription>> = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_CORE_PORTS_DRIVING_EVENT_STREAM_HPP
