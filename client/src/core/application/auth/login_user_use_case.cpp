#include "login_user_use_case.hpp"

#include "core/ports/driven/auth_service.hpp"

namespace client::app
{

LoginUserUseCase::LoginUserUseCase(ports::driven::ILoginUser& service)
    : service_(service)
{}

auto LoginUserUseCase::execute(const ports::LoginCommand& command)
        -> ports::ServerResult<shd::SessionToken>
{
    return service_.login_user(command);
}

} // namespace client::app
