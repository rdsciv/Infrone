#include "psdk/gimbal_manager.h"
#include <cmath>
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_gimbal_manager.h>
}
#endif

namespace sentinel {

bool GimbalManager::Initialize() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("[MOCK] Gimbal manager initialized");
#else
    T_DjiReturnCode ret = DjiGimbalManager_Init();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Gimbal manager init failed: 0x{:08X}", ret);
        return false;
    }
#endif
    initialized_ = true;
    return true;
}

bool GimbalManager::SetAngle(float pitch_deg, float roll_deg, float yaw_deg) {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return mock::Gimbal_SetAngle(pitch_deg, roll_deg, yaw_deg) == 0;
#else
    T_DjiGimbalManagerRotation rotation = {};
    rotation.rotationMode = DJI_GIMBAL_MANAGER_ROTATION_MODE_RELATIVE_ANGLE;
    rotation.pitch = pitch_deg;
    rotation.roll = roll_deg;
    rotation.yaw = yaw_deg;
    T_DjiReturnCode ret = DjiGimbalManager_Rotate(
        DJI_MOUNT_POSITION_PAYLOAD_PORT_NO1, rotation);
    return ret == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
#endif
}

bool GimbalManager::PointAt(double target_lat, double target_lon, double target_alt,
                             double drone_lat, double drone_lon, double drone_alt) {
    // Compute bearing and elevation from drone to target
    double dlat = (target_lat - drone_lat) * 111320.0;  // approx meters
    double dlon = (target_lon - drone_lon) * 111320.0 * std::cos(drone_lat * M_PI / 180.0);
    double dalt = target_alt - drone_alt;

    double horizontal_dist = std::sqrt(dlat * dlat + dlon * dlon);
    float pitch = static_cast<float>(std::atan2(-dalt, horizontal_dist) * 180.0 / M_PI);
    float yaw = static_cast<float>(std::atan2(dlon, dlat) * 180.0 / M_PI);

    return SetAngle(pitch, 0.0f, yaw);
}

}  // namespace sentinel
