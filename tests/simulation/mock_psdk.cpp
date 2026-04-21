#include "simulation/mock_psdk.h"
#include <spdlog/spdlog.h>

namespace sentinel::mock {

static FrameCallback g_liveview_cb;
static MockFlightState g_flight_state;

int DjiCore_Init() {
    spdlog::info("[MOCK] PSDK core initialized");
    return 0;
}

int DjiPlatform_Init() {
    spdlog::info("[MOCK] Platform initialized");
    return 0;
}

void RegisterAllModules() {
    spdlog::info("[MOCK] All modules registered");
}

void SetLiveviewCallback(FrameCallback cb) {
    g_liveview_cb = std::move(cb);
}

void InjectThermalFrame(const uint8_t* data, uint32_t len) {
    if (g_liveview_cb) {
        g_liveview_cb(data, len);
    }
}

void InjectRgbFrame(const uint8_t* data, uint32_t len) {
    if (g_liveview_cb) {
        g_liveview_cb(data, len);
    }
}

MockFlightState& GetFlightState() {
    return g_flight_state;
}

int FlightController_ObtainJoystickAuthority() {
    spdlog::info("[MOCK] Joystick authority obtained");
    g_flight_state.joystick_authority = true;
    return 0;
}

int FlightController_ReleaseJoystickAuthority() {
    spdlog::info("[MOCK] Joystick authority released");
    g_flight_state.joystick_authority = false;
    return 0;
}

int FlightController_ExecuteJoystickAction(float x, float y, float z, float yaw) {
    g_flight_state.latitude += y * 0.000001;
    g_flight_state.longitude += x * 0.000001;
    g_flight_state.altitude_m += z * 0.01;
    g_flight_state.heading_deg += yaw;
    return 0;
}

int WaypointV2_Pause() {
    spdlog::info("[MOCK] Waypoint mission paused at index {}",
                 g_flight_state.current_waypoint_index);
    g_flight_state.mission_paused = true;
    return 0;
}

int WaypointV2_Resume() {
    spdlog::info("[MOCK] Waypoint mission resumed from index {}",
                 g_flight_state.current_waypoint_index);
    g_flight_state.mission_paused = false;
    return 0;
}

int Gimbal_SetAngle(float pitch, float roll, float yaw) {
    spdlog::debug("[MOCK] Gimbal set to pitch={:.1f} roll={:.1f} yaw={:.1f}", pitch, roll, yaw);
    return 0;
}

int Widget_SetValue(const char* key, const char* value) {
    spdlog::debug("[MOCK] Widget {} = {}", key, value);
    return 0;
}

}  // namespace sentinel::mock
