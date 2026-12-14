#include "get_pending_requests_use_case.hpp"

#include "core/ports/driven/friendship_service.hpp"

namespace client::app
{

GetPendingRequestsUseCase::GetPendingRequestsUseCase(
    ports::driven::IGetPendingRequests& service
)
    : service_(service)
{}

auto GetPendingRequestsUseCase::execute(const shd::SessionToken& token)
    -> ports::ServerResult<std::vector<ports::PendingRequest>>
{
    return service_.get_pending_requests(token);
}

} // namespace client::app
