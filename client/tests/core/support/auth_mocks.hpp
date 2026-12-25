#pragma once

#include "core/ports/driven/auth_service.hpp"

#include <gmock/gmock.h>

namespace client::test::mock
{

using namespace ports;
using namespace ports::driven;

class RegisterUser : public ports::driven::IRegisterUser
{
public:
    MOCK_METHOD(ServerResult<shd::UserId>, register_user,
                (const RegisterCommand&), (override));
};

class LoginUser : public ports::driven::ILoginUser
{
public:
    MOCK_METHOD(ServerResult<shd::SessionToken>, login_user,
                (const LoginCommand&), (override));
};

} // namespace client::test::mock
