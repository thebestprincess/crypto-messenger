find_package(magic_enum CONFIG REQUIRED)

# Domain
add_library(server_domain STATIC
  src/core/domain/user/user.cpp
  src/core/domain/user/login.cpp
  src/core/domain/user/password_hash.cpp
  src/core/domain/friendship/friendship.cpp
  src/core/domain/secret_chat/secret_chat.cpp
  src/core/domain/secret_chat/secret_chat_member.cpp
)
target_include_directories(server_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(server_domain
  PUBLIC
    messenger::shared
    magic_enum::magic_enum
  PRIVATE
    messenger::warnings
    messenger::sanitizers
)

# Ports
add_library(server_ports INTERFACE)
target_include_directories(server_ports
  INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(server_ports INTERFACE server_domain)

# Application
add_library(server_application STATIC
  src/core/application/auth/register_user_use_case.cpp
  src/core/application/auth/login_user_use_case.cpp
  src/core/application/friendship/accept_request_use_case.cpp
  src/core/application/friendship/decline_request_use_case.cpp
  src/core/application/friendship/get_friends_use_case.cpp
  src/core/application/friendship/get_pending_requests_use_case.cpp
  src/core/application/friendship/remove_friend_use_case.cpp
  src/core/application/friendship/send_request_use_case.cpp
  src/core/application/friendship/unblock_friend_use_case.cpp
  src/core/application/secret_chat/create_chat_use_case.cpp
  src/core/application/secret_chat/connect_to_chat_use_case.cpp
  src/core/application/secret_chat/close_chat_use_case.cpp
  src/core/application/secret_chat/get_my_chats_use_case.cpp
  src/core/application/secret_chat/disconnect_from_chat_use_case.cpp
  src/core/application/messaging/send_fragment_use_case.cpp
  src/core/application/messaging/cancel_transfer_use_case.cpp
)
target_link_libraries(server_application
  PUBLIC
    server_domain
    server_ports
  PRIVATE
    messenger::warnings
    messenger::sanitizers
)

# Adapters
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(OpenSSL CONFIG REQUIRED)
find_package(libpqxx CONFIG REQUIRED)
find_package(redis++ CONFIG REQUIRED)
find_package(rabbitmq-c CONFIG REQUIRED)
find_package(libsodium CONFIG REQUIRED)
find_package(jwt-cpp CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_library(server_adapters
  STATIC
    # src/adapters/driving/grpc/grpc_server.cpp
    src/adapters/driving/grpc/auth_grpc_handler.cpp
    src/adapters/driving/grpc/error_mapper.cpp
    src/adapters/driving/grpc/friendship_grpc_handler.cpp
    src/adapters/driving/grpc/secret_chat_grpc_handler.cpp
    src/adapters/driving/grpc/event_stream_grpc_handler.cpp
    src/adapters/driving/grpc/messaging_grpc_handler.cpp
    src/adapters/driven/spdlog/spdlog_logger.cpp
    # src/adapters/driven/mocks/in_memory_user_repo.cpp
    src/adapters/driven/registry/in_memory_chat_connection_registry.cpp
    src/adapters/driven/events/in_memory_event_bus.cpp
    src/adapters/driven/messaging/in_memory_message_broker.cpp
    src/adapters/driven/security/sodium_password_hasher.cpp
    src/adapters/driven/security/jwt_token_service.cpp
    src/adapters/driven/postgres/pg_user_repository.cpp
    src/adapters/driven/postgres/pg_connection_pool.cpp
    src/adapters/driven/postgres/pg_friendship_repository.cpp
    src/adapters/driven/postgres/pg_secret_chat_repository.cpp
    src/adapters/driven/rabbitmq/rabbitmq_message_broker.cpp
)
target_link_libraries(server_adapters
  PUBLIC
    server_application
    messenger::proto
    gRPC::grpc++
    libpqxx::pqxx
    redis++::redis++_static
    rabbitmq::rabbitmq-static
    spdlog::spdlog
    OpenSSL::SSL
    OpenSSL::Crypto
    libsodium::libsodium
    jwt-cpp::jwt-cpp
    nlohmann_json::nlohmann_json
  PRIVATE
    messenger::warnings
    messenger::sanitizers
)

# Composition Root
add_executable(server_app
  src/app/config.cpp
  src/app/main.cpp
)
set_target_properties(server_app PROPERTIES OUTPUT_NAME "server")
target_link_libraries(server_app
  PRIVATE
    server_adapters
    messenger::warnings
    messenger::sanitizers
)

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
