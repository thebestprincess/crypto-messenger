find_package(GTest CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
include(GoogleTest)

add_executable(shared_tests
  chat_config_test.cpp
  dh_public_key_test.cpp
  encrypted_fragment_test.cpp
  ids_test.cpp
  iv_test.cpp
  json_config_test.cpp
  secure_buffer_test.cpp
  session_token_test.cpp
  timestamp_test.cpp
  transfer_id_test.cpp
)

target_link_libraries(shared_tests
  PRIVATE
    messenger::shared
    GTest::gtest_main
    nlohmann_json::nlohmann_json
    messenger::warnings
    messenger::sanitizers
)

gtest_discover_tests(shared_tests DISCOVERY_MODE PRE_TEST)
