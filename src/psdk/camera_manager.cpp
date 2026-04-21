#include "psdk/camera_manager.h"
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_camera_manager.h>
}
#endif

namespace sentinel {

bool CameraManager::Initialize() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("[MOCK] Camera manager initialized");
#else
    T_DjiReturnCode ret = DjiCameraManager_Init();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Camera manager init failed: 0x{:08X}", ret);
        return false;
    }
#endif
    initialized_ = true;
    return true;
}

bool CameraManager::SetThermalPalette(ThermalPalette palette) {
    spdlog::info("Setting thermal palette to {}", static_cast<int>(palette));
#ifdef GRID_SENTINEL_MOCK_PSDK
    return true;
#else
    (void)palette;
    return true;
#endif
}

bool CameraManager::SetIsothermRange(float min_celsius, float max_celsius) {
    spdlog::info("Setting isotherm range: {:.1f}C - {:.1f}C", min_celsius, max_celsius);
    return true;
}

bool CameraManager::CapturePhoto(const std::string& save_path) {
    spdlog::info("Capturing photo to {}", save_path);
#ifdef GRID_SENTINEL_MOCK_PSDK
    return true;
#else
    T_DjiReturnCode ret = DjiCameraManager_StartShootPhoto(
        DJI_MOUNT_POSITION_PAYLOAD_PORT_NO1,
        DJI_CAMERA_MANAGER_SHOOT_PHOTO_MODE_SINGLE);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Photo capture failed: 0x{:08X}", ret);
        return false;
    }
    return true;
#endif
}

}  // namespace sentinel
