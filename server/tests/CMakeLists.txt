find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(server_unit_tests
  core/application/auth/login_user_use_case_test.cpp
  core/application/auth/register_user_use_case_test.cpp
  core/application/friendship/accept_request_use_case_test.cpp
  core/application/friendship/decline_request_use_case_test.cpp
  core/application/friendship/get_friends_use_case_test.cpp
  core/application/friendship/get_pending_requests_use_case_test.cpp
  core/application/friendship/remove_friend_use_case_test.cpp
  core/application/friendship/send_request_use_case_test.cpp
  core/application/friendship/unblock_friend_use_case_test.cpp
  core/application/messaging/cancel_transfer_use_case_test.cpp
  core/application/messaging/send_fragment_use_case_test.cpp
  core/application/secret_chat/close_chat_use_case_test.cpp
  core/application/secret_chat/connect_to_chat_use_case_test.cpp
  core/application/secret_chat/create_chat_use_case_test.cpp
  core/application/secret_chat/disconnect_from_chat_use_case_test.cpp
  core/application/secret_chat/get_my_chats_use_case_test.cpp
  core/domain/friendship/friendship_test.cpp
  core/domain/secret_chat/secret_chat_test.cpp
  core/domain/secret_chat/secret_chat_member_test.cpp
  core/domain/user/login_test.cpp
  core/domain/user/password_hash_test.cpp
  core/domain/user/user_test.cpp
)

target_include_directories(server_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(server_unit_tests
  PRIVATE
    server_application
    GTest::gmock
    GTest::gtest_main
    messenger::warnings
    messenger::sanitizers
)

gtest_discover_tests(server_unit_tests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS server)
