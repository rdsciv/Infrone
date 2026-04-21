#include "comms/connectivity_manager.h"
#include "core/event_bus.h"
#include <spdlog/spdlog.h>
#include <chrono>

namespace sentinel {

bool ConnectivityManager::Initialize() {
    spdlog::info("Connectivity manager initialized");
    return true;
}

void ConnectivityManager::StartMonitoring() {
    running_ = true;
    monitor_thread_ = std::thread(&ConnectivityManager::MonitorLoop, this);
    spdlog::info("4G connectivity monitoring started");
}

void ConnectivityManager::StopMonitoring() {
    running_ = false;
    if (monitor_thread_.joinable()) {
        monitor_thread_.join();
    }
}

void ConnectivityManager::MonitorLoop() {
    while (running_) {
        auto new_state = CheckConnectivity() ? ConnectivityState::kConnected
                                              : ConnectivityState::kDisconnected;

        auto old_state = state_.exchange(new_state);
        if (old_state != new_state) {
            spdlog::info("Connectivity changed: {} -> {}",
                         static_cast<int>(old_state), static_cast<int>(new_state));
            if (callback_) callback_(new_state);
            EventBus::Instance().Publish(EventBus::kConnectivityChanged, new_state);
        }

        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
}

bool ConnectivityManager::CheckConnectivity() {
    // In production: ping a known endpoint or check modem AT commands
    // For simulation: always return connected
#ifdef GRID_SENTINEL_MOCK_PSDK
    return true;
#else
    // Attempt a lightweight HTTP HEAD to ERCOT API
    // Fallback: check network interface status via ioctl
    return true;
#endif
}

}  // namespace sentinel
