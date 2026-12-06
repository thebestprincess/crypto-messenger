#include <grpcpp/grpcpp.h>

#include "adapters/driving/grpc/auth_grpc_handler.hpp"

void run_grpc_server(server::adapters::driving::AuthGrpcHandler& auth_handler, const std::string& address) {
    grpc::ServerBuilder builder;
    // Слушаем порт (пока без TLS — InsecureServerCredentials)
    builder.AddListeningPort(address, grpc::InsecureServerCredentials());
    // Регистрируем наш сервис (позже сюда же добавишь ChatHandler, FriendshipHandler...)
    builder.RegisterService(&auth_handler);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    spdlog::info("gRPC server listening on {}", address);

    // Блокирует main-поток и обрабатывает входящие запросы, пока не нажмёшь Ctrl+C / не вызовешь Shutdown()
    server->Wait();
}
