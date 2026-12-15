#ifndef CLIENT_PORTS_DRIVEN_MESSAGING_HPP
#define CLIENT_PORTS_DRIVEN_MESSAGING_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "shared/session_token.hpp"

#include <stop_token>

namespace client::ports::driven
{

class ISendFragment
{
public:
    virtual ~ISendFragment() = default;

    [[nodiscard]]
    virtual auto send_fragment(
        const shd::SessionToken& token,
        const SendFragmentCommand& command,
        std::stop_token stop = {}
    ) -> ServerResult<shd::UserId> = 0;
};

class ITransferControl
{
public:
    virtual ~ITransferControl() = default;
    [[nodiscard]]
    virtual auto file_delivered(
        const shd::SessionToken& token,
        shd::ChatId chat,
        shd::MessageId message,
        std::stop_token stop
    ) -> ServerResult<bool> = 0;

    [[nodiscard]]
    virtual auto cancel_transfer(
        const shd::SessionToken& token,
        const CancelTransferCommand& command
    ) -> ServerResult<void> = 0;

    [[nodiscard]] virtual auto ack_cancellation(
        const shd::SessionToken& token,
        const shd::TransferId& id
    ) -> ServerResult<void> = 0;
};

class IAckFragment
{
public:
    virtual ~IAckFragment() = default;

    [[nodiscard]] virtual auto ack_fragment(
        const shd::SessionToken& token,
        const AckFragmentCommand& command
    ) -> ServerResult<void> = 0;
};

} // namespace client::ports::driven

#endif // CLIENT_PORTS_DRIVEN_MESSAGING_HPP
