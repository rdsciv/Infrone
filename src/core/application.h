#pragma once

#include "core/config_manager.h"
#include <atomic>
#include <string>

namespace sentinel {

enum class AppState : uint8_t {
    kUninitialized = 0,
    kInitCore,
    kInitPlatform,
    kRegisterModules,
    kRunning,
    kShutdown,
    kError,
};

class Application {
public:
    bool Initialize(const std::string& config_path);
    bool Run();
    void RequestShutdown();

    AppState GetState() const { return state_.load(); }
    const ConfigManager& Config() const { return config_; }

private:
    bool InitCore();
    bool InitPlatform();
    bool RegisterModules();

    std::atomic<AppState> state_{AppState::kUninitialized};
    ConfigManager config_;
    std::atomic<bool> shutdown_requested_{false};
};

}  // namespace sentinel
