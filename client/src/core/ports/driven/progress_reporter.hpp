#pragma once

#include "shared/ids.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace client::ports
{

enum class TransferPhase { Encrypting, Sending, AwaitingDelivery, Receiving, Decrypting, Failed };

struct FileProgress
{
    shd::ChatId chat;
    shd::MessageId message;
    std::optional<shd::UserId> sender;
    std::string name;
    TransferPhase phase;
    std::uint64_t processed;
    std::optional<std::uint64_t> total;
};

using ProgressReporter = std::function<void(const FileProgress&)>;

} // namespace client::ports
