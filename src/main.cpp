#include "core/application.h"
#include <csignal>
#include <spdlog/spdlog.h>

static sentinel::Application* g_app = nullptr;

static void SignalHandler(int sig) {
    spdlog::info("Received signal {}, requesting shutdown", sig);
    if (g_app) g_app->RequestShutdown();
}

int main(int argc, char* argv[]) {
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%t] %v");

    std::string config_path = "config/default.yaml";
    if (argc > 1) config_path = argv[1];

    sentinel::Application app;
    g_app = &app;

    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    if (!app.Initialize(config_path)) {
        spdlog::error("Initialization failed, exiting");
        return 1;
    }

    if (!app.Run()) {
        spdlog::error("Runtime error, exiting");
        return 1;
    }

    return 0;
}
