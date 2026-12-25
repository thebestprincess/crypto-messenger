find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(client_crypto_tests adapters/crypto/crypto_tests.cpp)
target_link_libraries(client_crypto_tests
  PRIVATE
    client_adapters
    GTest::gtest_main
    messenger::warnings
    messenger::sanitizers
)
gtest_discover_tests(client_crypto_tests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS "client;crypto")

add_executable(client_core_tests
  core/application/auth/login_user_use_case_test.cpp
  core/application/auth/register_user_use_case_test.cpp
  core/application/chat/chat_key_exchange_test.cpp
  core/application/chat/close_chat_use_case_test.cpp
  core/application/chat/connect_to_chat_use_case_test.cpp
  core/application/chat/create_chat_use_case_test.cpp
  core/application/chat/disconnect_from_chat_use_case_test.cpp
  core/application/chat/get_my_chats_use_case_test.cpp
  core/application/chat/local_chat_sync_test.cpp
  core/application/friendship/accept_request_use_case_test.cpp
  core/application/friendship/decline_request_use_case_test.cpp
  core/application/friendship/get_friends_use_case_test.cpp
  core/application/friendship/get_pending_requests_use_case_test.cpp
  core/application/friendship/remove_friend_use_case_test.cpp
  core/application/friendship/send_request_use_case_test.cpp
  core/application/friendship/unblock_friend_use_case_test.cpp
  core/application/messaging/ack_fragment_use_case_test.cpp
  core/application/messaging/get_chat_history_use_case_test.cpp
  core/application/messaging/receive_message_use_case_test.cpp
  core/application/messaging/send_fragment_use_case_test.cpp
  core/application/messaging/send_message_use_case_test.cpp
  core/application/messaging/subscribe_events_use_case_test.cpp
  core/domain/chat/local_chat_test.cpp
  core/domain/chat/local_message_test.cpp
  core/domain/crypto/cipher_modes_test.cpp
  core/domain/crypto/crypto_service_test.cpp
  core/domain/crypto/file_chunk_test.cpp
  core/domain/crypto/key_exchange_service_test.cpp
  core/domain/crypto/paddings_test.cpp
  core/domain/crypto/texts_test.cpp
)
target_include_directories(client_core_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(client_core_tests
  PRIVATE
    client_application
    GTest::gmock
    GTest::gtest_main
    messenger::warnings
    messenger::sanitizers
)
gtest_discover_tests(client_core_tests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS "client;core")
