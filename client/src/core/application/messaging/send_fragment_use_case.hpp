#ifndef CLIENT_CORE_APPLICATION_MESSAGING_SEND_FRAGMENT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_MESSAGING_SEND_FRAGMENT_USE_CASE_HPP

#include "core/ports/driving/messaging_service.hpp"

namespace client::ports::driven
{
class ISendFragment;
}

namespace client::app
{

class SendFragmentUseCase final : public ports::driving::ISendFragment
{
public:
    explicit SendFragmentUseCase(ports::driven::ISendFragment& remote);

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        const ports::SendFragmentCommand& command
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::ISendFragment& remote_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_MESSAGING_SEND_FRAGMENT_USE_CASE_HPP
