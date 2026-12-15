#pragma once

#include "core/ports/dto/server_dtos.hpp"

#include <vector>

namespace client::ports::driving
{

class IGetChatHistory
{
public:
    virtual ~IGetChatHistory() = default;
    [[nodiscard]] virtual auto execute(shd::ChatId chat, bool mark_read = false) const
        -> ServerResult<std::vector<domain::LocalMessage>> = 0;
};

} // namespace client::ports::driving
