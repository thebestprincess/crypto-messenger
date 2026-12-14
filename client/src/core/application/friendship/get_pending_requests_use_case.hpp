#ifndef CLIENT_APP_FRIENDSHIP_GET_PENDING_REQUESTS_USE_CASE_HPP
#define CLIENT_APP_FRIENDSHIP_GET_PENDING_REQUESTS_USE_CASE_HPP

#include "core/ports/driving/friendship_service.hpp"

namespace client::ports::driven
{
class IGetPendingRequests;
}

namespace client::app
{

class GetPendingRequestsUseCase final : public ports::driving::IGetPendingRequests
{
public:
    explicit GetPendingRequestsUseCase(ports::driven::IGetPendingRequests& service);

    [[nodiscard]] auto execute(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::PendingRequest>> override;

private:
    ports::driven::IGetPendingRequests& service_;
};

} // namespace client::app

#endif // CLIENT_APP_FRIENDSHIP_GET_PENDING_REQUESTS_USE_CASE_HPP
