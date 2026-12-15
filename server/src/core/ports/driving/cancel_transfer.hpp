#pragma once

#include "core/domain/shared/errors.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <optional>

namespace server::ports::driving
{

struct CancelTransferCommand
{
    shd::UserId caller;
    shd::ChatId chat;
    shd::MessageId message;
    std::optional<shd::UserId> sender;
};

class ICancelTransfer
{
public:
    virtual ~ICancelTransfer() = default;

    [[nodiscard]] virtual auto execute(const CancelTransferCommand& command)
        -> std::expected<void, domain::MessageError> = 0;
};

} // namespace server::ports::driving
