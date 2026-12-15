#include "send_fragment_use_case.hpp"

#include "core/ports/driven/messaging_service.hpp"

namespace client::app
{

SendFragmentUseCase::SendFragmentUseCase(ports::driven::ISendFragment& remote)
    : remote_(remote)
{}

auto SendFragmentUseCase::execute(
    const shd::SessionToken& token,
    const ports::SendFragmentCommand& command
)
    -> ports::ServerResult<void>
{
    if (command.ciphertext.empty() || command.ciphertext.size() > shd::EncryptedFragment::max_payload_bytes)
    {
        return std::unexpected(domain::ServerError{
            domain::ServerErrorKind::InvalidRequest, "Invalid fragment size"
        });
    }
    const auto result { remote_.send_fragment(token, command) };
    if (!result)
    {
        return std::unexpected(result.error());
    }
    return {};
}

} // namespace client::app
