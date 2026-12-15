#include "adapters/driving/ui/cli.hpp"
#include "client_application.hpp"

#include <cstdlib>
#include <print>

auto main(int argc, char** argv)
    -> int
try
{
    return client::app::run_client(client::app::load_config(argc, argv, CLIENT_DATA_DIRECTORY),
        client::adapters::driving::run_cli);
}
catch (const std::exception& error)
{
    std::println(stderr, "Client startup failed: {}", error.what());
    return EXIT_FAILURE;
}
