cmake_minimum_required(VERSION 3.25)
project(messenger VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_SERVER "Build server application" ON)
option(BUILD_CLIENT "Build client application" OFF)
option(BUILD_TESTS  "Build unit/integration tests" ON)
option(ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)

if(BUILD_TESTS)
    enable_testing()
endif()

add_library(messenger_warnings INTERFACE)
target_compile_features(messenger_warnings INTERFACE cxx_std_23)
if(MSVC)
    target_compile_options(messenger_warnings INTERFACE /W4 /WX)
else()
    target_compile_options(messenger_warnings
        INTERFACE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()
add_library(messenger::warnings ALIAS messenger_warnings)


add_library(messenger_sanitizers INTERFACE)
add_library(messenger::sanitizers ALIAS messenger_sanitizers)
if(ENABLE_SANITIZERS)
    if(MSVC)
        target_compile_options(messenger_sanitizers
          INTERFACE
            /fsanitize=address
        )
    else()
        set(_san_flags
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-optimize-sibling-calls
        )
        target_compile_options(messenger_sanitizers
          INTERFACE
            ${_san_flags}
        )
        target_link_options(messenger_sanitizers
          INTERFACE
            -fsanitize=address,undefined
        )
    endif()
endif()

# add_subdirectory(shared)
# add_subdirectory(proto)

if(BUILD_SERVER)
    add_subdirectory(server)
endif()

# if(BUILD_CLIENT)
#     add_subdirectory(client)
# endif()
