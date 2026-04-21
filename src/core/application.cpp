#include "core/application.h"
#include <spdlog/spdlog.h>
#include <thread>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
namespace psdk = sentinel::mock;
#else
extern "C" {
#include <dji_typedef.h>
#include <dji_core.h>
#include <dji_platform.h>
#include <dji_logger.h>
#include <dji_aircraft_info.h>
}
#endif

namespace sentinel {

bool Application::Initialize(const std::string& config_path) {
    spdlog::info("Grid Sentinel initializing...");

    if (!config_.Load(config_path)) {
        spdlog::error("Failed to load configuration");
        state_ = AppState::kError;
        return false;
    }

    if (!InitCore()) return false;
    if (!InitPlatform()) return false;
    if (!RegisterModules()) return false;

    state_ = AppState::kRunning;
    spdlog::info("Grid Sentinel initialization complete");
    return true;
}

bool Application::InitCore() {
    state_ = AppState::kInitCore;
    spdlog::info("Initializing PSDK core...");

#ifdef GRID_SENTINEL_MOCK_PSDK
    if (psdk::DjiCore_Init() != 0) {
#else
    T_DjiUserInfo user_info = {};
    T_DjiReturnCode ret = DjiCore_Init(&user_info);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
#endif
        spdlog::error("PSDK core initialization failed");
        state_ = AppState::kError;
        return false;
    }

    spdlog::info("PSDK core initialized");
    return true;
}

bool Application::InitPlatform() {
    state_ = AppState::kInitPlatform;
    spdlog::info("Initializing platform adapters...");

#ifdef GRID_SENTINEL_MOCK_PSDK
    if (psdk::DjiPlatform_Init() != 0) {
#else
    T_DjiReturnCode ret = DjiPlatform_RegHalUartHandler(nullptr);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
#endif
        spdlog::error("Platform initialization failed");
        state_ = AppState::kError;
        return false;
    }

    spdlog::info("Platform initialized");
    return true;
}

bool Application::RegisterModules() {
    state_ = AppState::kRegisterModules;
    spdlog::info("Registering PSDK modules...");

#ifdef GRID_SENTINEL_MOCK_PSDK
    psdk::RegisterAllModules();
#else
    T_DjiReturnCode ret = DjiAircraftInfo_GetBaseInfo(nullptr);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::warn("Could not query aircraft info (may be in simulation mode)");
    }
#endif

    spdlog::info("Modules registered");
    return true;
}

bool Application::Run() {
    if (state_ != AppState::kRunning) {
        spdlog::error("Cannot run: application not in running state");
        return false;
    }

    spdlog::info("Grid Sentinel main loop started");

    while (!shutdown_requested_.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    state_ = AppState::kShutdown;
    spdlog::info("Grid Sentinel shutting down");
    return true;
}

void Application::RequestShutdown() {
    shutdown_requested_ = true;
}

}  // namespace sentinel
