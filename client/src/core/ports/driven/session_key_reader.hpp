#pragma once

#include "core/ports/dto/server_dtos.hpp"
#include "shared/secure_buffer.hpp"

namespace client::ports::driven
{

class ISessionKeyReader
{
public:
    virtual ~ISessionKeyReader() = default;

    [[nodiscard]] virtual auto read_key(shd::ChatId chat) const
        -> ServerResult<shd::SecureBuffer> = 0;
};

} // namespace client::ports::driven
