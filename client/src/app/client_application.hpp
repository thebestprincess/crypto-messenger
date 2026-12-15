#pragma once

#include "adapters/driving/ui/client_use_cases.hpp"

#include "config.hpp"
#include <functional>

namespace client::app
{

using RunClientUi = std::function<int(const adapters::driving::ClientUseCases&)>;

auto run_client(const Config& config, const RunClientUi& run_ui) -> int;

} // namespace client::app
