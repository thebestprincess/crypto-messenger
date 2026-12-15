#pragma once

#include "client_use_cases.hpp"

namespace client::adapters::driving
{

using CliUseCases = ClientUseCases;

auto run_cli(const CliUseCases& use_cases) -> int;

} // namespace client::adapters::driving
