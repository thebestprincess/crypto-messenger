#ifndef CLIENT_CORE_PORTS_DRIVING_MESSAGE_SENDER_HPP
#define CLIENT_CORE_PORTS_DRIVING_MESSAGE_SENDER_HPP

#include "core/ports/dto/server_dtos.hpp"
#include "core/domain/crypto/texts.hpp"
#include "shared/session_token.hpp"

#include <filesystem>
#include <stop_token>
#include <variant>

namespace client::ports::driving
{

struct SendMessageCommand
{
    shd::ChatId chat;
    std::variant<domain::PlainText, std::filesystem::path> payload;
};

struct SendOptions
{
    ProgressReporter progress;
    std::stop_token stop;
};

class ISendMessage
{
public:
    virtual ~ISendMessage() = default;

    [[nodiscard]] virtual auto execute(
        const shd::SessionToken& token,
        const SendMessageCommand& command,
        const SendOptions& options = {}
    ) -> ServerResult<shd::MessageId> = 0;
};

class ICancelIncomingTransfer
{
public:
    virtual ~ICancelIncomingTransfer() = default;
    [[nodiscard]]
    virtual auto cancel_incoming(
        const shd::SessionToken& token,
        const shd::TransferId& id
    ) -> ServerResult<void> = 0;
};

class ISendFragment
{
public:
    virtual ~ISendFragment() = default;

    [[nodiscard]]
    virtual auto execute(
        const shd::SessionToken& token,
        const SendFragmentCommand& command
    ) -> ServerResult<void> = 0;
};

class IAckFragment
{
public:
    virtual ~IAckFragment() = default;

    [[nodiscard]]
    virtual auto execute(
        const shd::SessionToken& token,
        const AckFragmentCommand& command
    ) -> ServerResult<void> = 0;
};

} // namespace client::ports::driving

#endif // CLIENT_CORE_PORTS_DRIVING_MESSAGE_SENDER_HPP
