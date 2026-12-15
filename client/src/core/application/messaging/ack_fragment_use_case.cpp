#include "ack_fragment_use_case.hpp"

#include "core/ports/driven/messaging_service.hpp"

namespace client::app
{

AckFragmentUseCase::AckFragmentUseCase(ports::driven::IAckFragment& remote)
    : remote_(remote)
{}

auto AckFragmentUseCase::execute(
    const shd::SessionToken& token,
    const ports::AckFragmentCommand& command
)
    -> ports::ServerResult<void>
{
    return remote_.ack_fragment(token, command);
}

} // namespace client::app
