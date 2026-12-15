# Domain
find_package(Boost CONFIG REQUIRED)
find_package(OpenSSL CONFIG REQUIRED)

add_library(client_domain STATIC
    src/core/domain/chat/local_chat.cpp
    src/core/domain/chat/local_message.cpp
    src/core/domain/crypto/file_chunk.cpp
    src/core/domain/crypto/key_exchange_service.cpp
    src/core/domain/crypto/paddings.cpp
)
target_include_directories(client_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(client_domain
  PUBLIC  messenger::shared
  PRIVATE
    Boost::headers
    OpenSSL::Crypto
    messenger::warnings
    messenger::sanitizers
)

# Ports
add_library(client_ports INTERFACE)
target_include_directories(client_ports
  INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(client_ports INTERFACE client_domain)

# Application
add_library(client_application STATIC
    src/core/application/auth/register_user_use_case.cpp
    src/core/application/auth/login_user_use_case.cpp
    src/core/application/friendship/send_request_use_case.cpp
    src/core/application/friendship/accept_request_use_case.cpp
    src/core/application/friendship/decline_request_use_case.cpp
    src/core/application/friendship/remove_friend_use_case.cpp
    src/core/application/friendship/unblock_friend_use_case.cpp
    src/core/application/friendship/get_friends_use_case.cpp
    src/core/application/friendship/get_pending_requests_use_case.cpp
    src/core/application/chat/chat_key_exchange.cpp
    src/core/application/chat/create_chat_use_case.cpp
    src/core/application/chat/connect_to_chat_use_case.cpp
    src/core/application/chat/disconnect_from_chat_use_case.cpp
    src/core/application/chat/close_chat_use_case.cpp
    src/core/application/chat/get_my_chats_use_case.cpp
    src/core/application/chat/local_chat_sync.cpp
    src/core/application/messaging/send_fragment_use_case.cpp
    src/core/application/messaging/send_message_use_case.cpp
    src/core/application/messaging/receive_message_use_case.cpp
    src/core/application/messaging/get_chat_history_use_case.cpp
    src/core/application/messaging/ack_fragment_use_case.cpp
    src/core/application/messaging/subscribe_events_use_case.cpp
)
target_link_libraries(client_application
  PUBLIC
    client_domain
    client_ports
  PRIVATE
    messenger::warnings
    messenger::sanitizers
)

# Adapters
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(SQLiteCpp CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SecretService REQUIRED IMPORTED_TARGET libsecret-1>=0.19)

add_library(client_adapters STATIC
    src/adapters/driven/crypto/camellia_cipher.cpp
    src/adapters/driven/crypto/crypto_provider.cpp
    src/adapters/driven/crypto/secret_service_key_store.cpp
    src/adapters/driven/filesystem/local_file_system.cpp
    src/adapters/driven/sqlite/sqlite_chat_database.cpp
    src/adapters/driven/sqlite/sqlite_local_chat_repository.cpp
    src/adapters/driven/sqlite/sqlite_local_message_repository.cpp
    src/adapters/driven/grpc/auth_grpc_client.cpp
    src/adapters/driven/grpc/event_stream_grpc_client.cpp
    src/adapters/driven/grpc/friendship_grpc_client.cpp
    src/adapters/driven/grpc/grpc_event_subscription.cpp
    src/adapters/driven/grpc/messaging_grpc_client.cpp
    src/adapters/driven/grpc/chat_service_grpc_client.cpp
    src/adapters/driving/ui/cli.cpp
)
target_link_libraries(client_adapters
  PUBLIC
    client_application
    messenger::proto
    SQLiteCpp
    OpenSSL::SSL
    OpenSSL::Crypto
  PRIVATE
    PkgConfig::SecretService
    messenger::warnings
    messenger::sanitizers
)

set_property(
  DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    migrations/001_create_local_chats.sql
    migrations/002_create_local_messages.sql
)
file(READ migrations/001_create_local_chats.sql CREATE_LOCAL_CHATS_SQL)
file(READ migrations/002_create_local_messages.sql CREATE_LOCAL_MESSAGES_SQL)
configure_file(
  src/adapters/driven/sqlite/sqlite_migrations.hpp.in
  generated/sqlite_migrations.hpp @ONLY
)
target_include_directories(client_adapters
  PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)

# Composition Root
find_package(nlohmann_json CONFIG REQUIRED)
add_library(client_composition
  STATIC
    src/app/chat_profile.cpp
    src/app/client_application.cpp
    src/app/config.cpp
)
target_link_libraries(client_composition
  PUBLIC
    client_adapters
  PRIVATE
    nlohmann_json::nlohmann_json
    messenger::warnings
    messenger::sanitizers
)

add_executable(client_app
    src/app/main.cpp
)
target_compile_definitions(client_app
  PRIVATE
    CLIENT_DATA_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
set_target_properties(client_app PROPERTIES OUTPUT_NAME "client")
target_link_libraries(client_app
  PRIVATE
    client_composition
    messenger::warnings
    messenger::sanitizers
)

option(BUILD_QML_CLIENT "Build the Qt Quick desktop client" ON)
if(BUILD_QML_CLIENT)
    find_package(Qt6 6.5 COMPONENTS Quick QuickControls2 QuickDialogs2 QUIET)
    if(Qt6_FOUND)
        qt_add_executable(client_qml
            src/app/qml_main.cpp
            src/adapters/driving/ui/quick_client.cpp
            src/adapters/driving/ui/quick_client.hpp
        )
        set_target_properties(client_qml PROPERTIES AUTOMOC ON)
        set(qml_dir src/adapters/driving/ui/qml)
        foreach(
          qml_file
          Main.qml
          ActionButton.qml
          FileTransferCard.qml
          Theme.qml
        )
            set_source_files_properties(${qml_dir}/${qml_file}
              PROPERTIES
                QT_RESOURCE_ALIAS
                ${qml_file}
            )
        endforeach()
        qt_add_qml_module(
          client_qml
          URI
          Messenger
          RESOURCE_PREFIX
          /qt/qml
            QML_FILES
              ${qml_dir}/Main.qml
              ${qml_dir}/ActionButton.qml
              ${qml_dir}/FileTransferCard.qml
              ${qml_dir}/Theme.qml
        )
        target_compile_definitions(client_qml
          PRIVATE
            CLIENT_DATA_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/data"
        )
        target_link_libraries(client_qml
          PRIVATE
            client_composition
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::QuickDialogs2
            messenger::warnings messenger::sanitizers
        )
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            # Keep the bundled static OpenSSL symbols local. System Qt links to its own libcrypto.
            target_link_options(client_qml
              PRIVATE
                "LINKER:--exclude-libs,libcrypto.a:libssl.a"
            )
        endif()
    else()
        message(STATUS "Qt Quick SDK unavailable, client_qml target skipped")
    endif()
endif()

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
