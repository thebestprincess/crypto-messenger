#ifndef CLIENT_CORE_APPLICATION_MESSAGING_ACK_FRAGMENT_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_MESSAGING_ACK_FRAGMENT_USE_CASE_HPP

#include "core/ports/driving/messaging_service.hpp"

namespace client::ports::driven
{
class IAckFragment;
}

namespace client::app
{

class AckFragmentUseCase final : public ports::driving::IAckFragment
{
public:
    explicit AckFragmentUseCase(ports::driven::IAckFragment& remote);

    [[nodiscard]] auto execute(
        const shd::SessionToken& token,
        const ports::AckFragmentCommand& command
    ) -> ports::ServerResult<void> override;

private:
    ports::driven::IAckFragment& remote_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_MESSAGING_ACK_FRAGMENT_USE_CASE_HPP
