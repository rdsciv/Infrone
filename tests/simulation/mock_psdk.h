#pragma once

#include <cstdint>
#include <functional>

namespace sentinel::mock {

using FrameCallback = std::function<void(const uint8_t* data, uint32_t len)>;

int DjiCore_Init();
int DjiPlatform_Init();
void RegisterAllModules();

void SetLiveviewCallback(FrameCallback cb);
void InjectThermalFrame(const uint8_t* data, uint32_t len);
void InjectRgbFrame(const uint8_t* data, uint32_t len);

struct MockFlightState {
    double latitude = 30.267;
    double longitude = -97.743;
    double altitude_m = 50.0;
    float heading_deg = 0.0f;
    bool is_flying = true;
    bool joystick_authority = false;
    bool mission_paused = false;
    int current_waypoint_index = 0;
};

MockFlightState& GetFlightState();

int FlightController_ObtainJoystickAuthority();
int FlightController_ReleaseJoystickAuthority();
int FlightController_ExecuteJoystickAction(float x, float y, float z, float yaw);

int WaypointV2_Pause();
int WaypointV2_Resume();

int Gimbal_SetAngle(float pitch, float roll, float yaw);

int Widget_SetValue(const char* key, const char* value);

}  // namespace sentinel::mock
