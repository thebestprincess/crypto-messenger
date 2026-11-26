add_library(messenger_shared STATIC
  src/shared/dh_public_key.cpp
  src/shared/encrypted_fragment.cpp
  src/shared/iv.cpp
  src/shared/secure_buffer.cpp
  src/shared/timestamp.cpp
)
add_library(messenger::shared ALIAS messenger_shared)

target_include_directories(messenger_shared
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(messenger_shared PUBLIC cxx_std_23)
target_link_libraries(messenger_shared PRIVATE messenger::warnings)
target_link_libraries(messenger_shared PRIVATE messenger::sanitizers)

if(BUILD_TESTS)
  add_subdirectory(tests)
endif()
