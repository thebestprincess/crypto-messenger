#pragma once

#include "core/ports/driven/friendship_service.hpp"

#include <gmock/gmock.h>

namespace client::test::mock
{

using namespace ports;
using namespace ports::driven;

class SendFriendshipRequest : public ports::driven::ISendFriendshipRequest
{
public:
    MOCK_METHOD(ServerResult<shd::FriendshipId>, send_request,
                (const shd::SessionToken&, shd::UserId), (override));
};

class AcceptFriendshipRequest : public ports::driven::IAcceptFriendshipRequest
{
public:
    MOCK_METHOD(ServerResult<void>, accept_request,
                (const shd::SessionToken&, shd::FriendshipId), (override));
};

class DeclineFriendshipRequest : public ports::driven::IDeclineFriendshipRequest
{
public:
    MOCK_METHOD(ServerResult<void>, decline_request,
                (const shd::SessionToken&, shd::FriendshipId), (override));
};

class RemoveFriend : public ports::driven::IRemoveFriend
{
public:
    MOCK_METHOD(ServerResult<void>, remove_friend,
                (const shd::SessionToken&, shd::UserId), (override));
};

class UnblockFriend : public ports::driven::IUnblockFriend
{
public:
    MOCK_METHOD(ServerResult<void>, unblock_friend,
                (const shd::SessionToken&, shd::UserId), (override));
};

class GetFriends : public ports::driven::IGetFriends
{
public:
    MOCK_METHOD(ServerResult<std::vector<FriendInfo>>, get_friends,
                (const shd::SessionToken&), (override));
};

class GetPendingRequests : public ports::driven::IGetPendingRequests
{
public:
    MOCK_METHOD(ServerResult<std::vector<PendingRequest>>, get_pending_requests,
                (const shd::SessionToken&), (override));
};

} // namespace client::test::mock
