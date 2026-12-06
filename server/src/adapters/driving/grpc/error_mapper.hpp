#ifndef SERVER_ADAPTERS_DRIVING_ERROR_MAPPER_HPP
#define SERVER_ADAPTERS_DRIVING_ERROR_MAPPER_HPP

#include "core/domain/shared/errors.hpp"

#include <grpcpp/support/status.h>

namespace server::adapters::driving
{

[[nodiscard]] grpc::Status to_grpc_status(const domain::AuthError& err);
[[nodiscard]] grpc::Status to_grpc_status(const domain::ChatError& err);
[[nodiscard]] grpc::Status to_grpc_status(const domain::FriendError& err);
[[nodiscard]] grpc::Status to_grpc_status(const domain::MessageError& err);

} // namespace server::adapters::driving

#endif // SERVER_ADAPTERS_DRIVING_ERROR_MAPPER_HPP
