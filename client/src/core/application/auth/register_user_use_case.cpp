#include "register_user_use_case.hpp"

#include "core/ports/driven/auth_service.hpp"

namespace client::app
{

RegisterUserUseCase::RegisterUserUseCase(ports::driven::IRegisterUser& service)
    : service_(service)
{}

auto RegisterUserUseCase::execute(const ports::RegisterCommand& command)
        -> ports::ServerResult<shd::UserId>
{
    return service_.register_user(command);
}

} // namespace client::app
