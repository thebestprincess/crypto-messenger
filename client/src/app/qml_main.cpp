#include "adapters/driving/ui/quick_client.hpp"
#include "client_application.hpp"

#include <cstdlib>
#include <print>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

auto main(int argc, char** argv)
    -> int
try
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Crypto Messenger"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    const auto config { client::app::load_config(argc, argv, CLIENT_DATA_DIRECTORY) };
    return client::app::run_client(config, [&application](const auto& dependencies)
    {
        client::adapters::driving::QuickClient controller(dependencies);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{QStringLiteral("backend"), QVariant::fromValue(&controller)}});
        engine.loadFromModule(QStringLiteral("Messenger"), QStringLiteral("Main"));
        return engine.rootObjects().isEmpty() ? 1 : application.exec();
    });
}
catch (const std::exception& error)
{
    std::println(stderr, "Client startup failed: {}", error.what());
    return EXIT_FAILURE;
}
