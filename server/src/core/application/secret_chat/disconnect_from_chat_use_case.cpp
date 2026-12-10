#include "disconnect_from_chat_use_case.hpp"

namespace server::app
{

DisconnectFromChatUseCase::DisconnectFromChatUseCase(
    ports::driven::IChatConnectionRegistry& connection_registry,
    ports::driven::ILogger& logger
)
    : connection_registry_(connection_registry)
    , logger_(logger)
{}

auto DisconnectFromChatUseCase::execute(
    const ports::driving::DisconnectFromChatRequest& cmd
)
    -> std::expected<ports::driving::DisconnectFromChatResponse, domain::ChatError>
{
    const auto detached { connection_registry_.detach(cmd.chat_id, cmd.caller) };
    if (!detached)
    {
        logger_.error(
            "Failed to detach user id={} from secret chat id={}",
            cmd.caller.value(),
            cmd.chat_id.value()
        );
        return std::unexpected(domain::ChatError::InternalError);
    }

    return ports::driving::DisconnectFromChatResponse{};
}

} // namespace server::app
