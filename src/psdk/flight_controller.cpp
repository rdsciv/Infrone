#include "psdk/flight_controller.h"
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_flight_controller.h>
#include <dji_fc_subscription.h>
}
#endif

namespace sentinel {

bool FlightController::Initialize() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("[MOCK] Flight controller initialized");
#else
    T_DjiReturnCode ret = DjiFlightController_Init();
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Flight controller init failed: 0x{:08X}", ret);
        return false;
    }
#endif
    initialized_ = true;
    return true;
}

bool FlightController::ObtainJoystickAuthority() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    int rc = mock::FlightController_ObtainJoystickAuthority();
    has_authority_ = (rc == 0);
#else
    T_DjiReturnCode ret = DjiFlightController_ObtainJoystickCtrlAuthority();
    has_authority_ = (ret == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS);
    if (!has_authority_) {
        spdlog::error("Failed to obtain joystick authority: 0x{:08X}", ret);
    }
#endif
    return has_authority_;
}

bool FlightController::ReleaseJoystickAuthority() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    mock::FlightController_ReleaseJoystickAuthority();
#else
    DjiFlightController_ReleaseJoystickCtrlAuthority();
#endif
    has_authority_ = false;
    return true;
}

bool FlightController::ExecuteJoystickAction(float x, float y, float z, float yaw) {
    if (!has_authority_) {
        spdlog::warn("Cannot execute joystick action: no authority");
        return false;
    }

#ifdef GRID_SENTINEL_MOCK_PSDK
    return mock::FlightController_ExecuteJoystickAction(x, y, z, yaw) == 0;
#else
    T_DjiFlightControllerJoystickCommand cmd = {};
    cmd.x = x;
    cmd.y = y;
    cmd.z = z;
    cmd.yaw = yaw;
    T_DjiReturnCode ret = DjiFlightController_ExecuteJoystickAction(cmd);
    return ret == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS;
#endif
}

GpsCoord FlightController::GetCurrentPosition() const {
#ifdef GRID_SENTINEL_MOCK_PSDK
    auto& state = mock::GetFlightState();
    return {state.latitude, state.longitude, state.altitude_m};
#else
    return {0, 0, 0};
#endif
}

float FlightController::GetHeading() const {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return mock::GetFlightState().heading_deg;
#else
    return 0.0f;
#endif
}

float FlightController::GetAltitudeAGL() const {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return static_cast<float>(mock::GetFlightState().altitude_m);
#else
    return 0.0f;
#endif
}

}  // namespace sentinel
