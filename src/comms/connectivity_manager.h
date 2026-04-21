#pragma once

#include "core/types.h"
#include <atomic>
#include <functional>
#include <thread>

namespace sentinel {

class ConnectivityManager {
public:
    using StateCallback = std::function<void(ConnectivityState)>;

    bool Initialize();
    void StartMonitoring();
    void StopMonitoring();

    ConnectivityState GetState() const { return state_.load(); }
    bool IsConnected() const { return state_.load() == ConnectivityState::kConnected; }

    void OnStateChanged(StateCallback callback) { callback_ = std::move(callback); }

private:
    void MonitorLoop();
    bool CheckConnectivity();

    std::atomic<ConnectivityState> state_{ConnectivityState::kDisconnected};
    StateCallback callback_;
    std::thread monitor_thread_;
    std::atomic<bool> running_{false};
};

}  // namespace sentinel
