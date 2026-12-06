#pragma once

#include "core/domain/user/login.hpp"
#include "shared/ids.hpp"

namespace server::ports
{

struct FriendInfoDto
{
    shd::UserId user_id;
    domain::Login login;
};

struct PendingRequestDto
{
    shd::FriendshipId friendship_id;
    shd::UserId sender_id;
    domain::Login sender_login;
};

} // namespace server::ports
