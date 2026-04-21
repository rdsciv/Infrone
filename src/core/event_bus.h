#pragma once

#include <any>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace sentinel {

using EventCallback = std::function<void(const std::any&)>;

class EventBus {
public:
    static EventBus& Instance();

    template <typename T>
    void Subscribe(const std::string& event_name, std::function<void(const T&)> handler) {
        std::lock_guard lock(mutex_);
        handlers_[event_name].push_back(
            [handler = std::move(handler)](const std::any& data) {
                handler(std::any_cast<const T&>(data));
            });
    }

    template <typename T>
    void Publish(const std::string& event_name, const T& data) {
        std::vector<EventCallback> callbacks;
        {
            std::lock_guard lock(mutex_);
            auto it = handlers_.find(event_name);
            if (it == handlers_.end()) return;
            callbacks = it->second;
        }
        for (auto& cb : callbacks) {
            cb(std::any(data));
        }
    }

    static constexpr const char* kDetection = "detection";
    static constexpr const char* kGridStressUpdate = "grid_stress_update";
    static constexpr const char* kRiskScoreComputed = "risk_score_computed";
    static constexpr const char* kVlmDescriptionReady = "vlm_description_ready";
    static constexpr const char* kOrbitRequested = "orbit_requested";
    static constexpr const char* kOrbitCompleted = "orbit_completed";
    static constexpr const char* kConnectivityChanged = "connectivity_changed";
    static constexpr const char* kFindingReady = "finding_ready";

private:
    EventBus() = default;
    std::mutex mutex_;
    std::unordered_map<std::string, std::vector<EventCallback>> handlers_;
};

}  // namespace sentinel
