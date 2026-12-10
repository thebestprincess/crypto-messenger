find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

message(STATUS "Using protoc: ${Protobuf_PROTOC_EXECUTABLE}")

add_library(messenger_proto STATIC
  auth.proto
  friendship.proto
  secret_chat.proto
  event_stream.proto
  # message.proto
)
target_compile_features(messenger_proto PUBLIC cxx_std_23)
add_library(messenger::proto ALIAS messenger_proto)

target_link_libraries(messenger_proto
  PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

target_include_directories(messenger_proto
  PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
)

protobuf_generate(
  TARGET messenger_proto
  LANGUAGE cpp
)

protobuf_generate(
  TARGET messenger_proto
  LANGUAGE grpc
  GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc
  PLUGIN "protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>"
)
