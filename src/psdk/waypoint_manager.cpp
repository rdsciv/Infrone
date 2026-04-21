#include "psdk/waypoint_manager.h"
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_waypoint_v2.h>
}
#endif

namespace sentinel {

bool WaypointManager::Initialize() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("[MOCK] Waypoint manager initialized");
#else
    T_DjiReturnCode ret = DjiWaypointV2_Init();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Waypoint manager init failed: 0x{:08X}", ret);
        return false;
    }
#endif
    initialized_ = true;
    return true;
}

bool WaypointManager::PauseMission() {
    if (paused_) {
        spdlog::warn("Mission already paused");
        return true;
    }

#ifdef GRID_SENTINEL_MOCK_PSDK
    int rc = mock::WaypointV2_Pause();
    if (rc != 0) return false;
    pause_waypoint_index_ = mock::GetFlightState().current_waypoint_index;
    auto& state = mock::GetFlightState();
    resume_position_ = {state.latitude, state.longitude, state.altitude_m};
#else
    T_DjiReturnCode ret = DjiWaypointV2_Pause();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Failed to pause waypoint mission: 0x{:08X}", ret);
        return false;
    }
#endif

    paused_ = true;
    spdlog::info("Waypoint mission paused at index {}", pause_waypoint_index_);
    return true;
}

bool WaypointManager::ResumeMission() {
    if (!paused_) {
        spdlog::warn("Mission not paused");
        return true;
    }

#ifdef GRID_SENTINEL_MOCK_PSDK
    int rc = mock::WaypointV2_Resume();
    if (rc != 0) return false;
#else
    T_DjiReturnCode ret = DjiWaypointV2_Resume();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Failed to resume waypoint mission: 0x{:08X}", ret);
        return false;
    }
#endif

    paused_ = false;
    spdlog::info("Waypoint mission resumed from index {}", pause_waypoint_index_);
    return true;
}

int WaypointManager::GetCurrentWaypointIndex() const {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return mock::GetFlightState().current_waypoint_index;
#else
    return pause_waypoint_index_;
#endif
}

}  // namespace sentinel
