#pragma once

#include "ids.hpp"

namespace shd
{

struct TransferId
{
    ChatId chat;
    UserId sender;
    MessageId message;

    auto operator<=>(const TransferId&) const = default;
};

struct TransferCancelled
{
    TransferId transfer;
    bool by_sender;
    bool disconnected {};
};

} // namespace shd
