#pragma once

#include "core/types.h"

namespace sentinel {

class FlightController {
public:
    bool Initialize();

    bool ObtainJoystickAuthority();
    bool ReleaseJoystickAuthority();
    bool HasJoystickAuthority() const { return has_authority_; }

    // Joystick mode: command position/velocity directly
    // x: east velocity (m/s), y: north velocity (m/s)
    // z: vertical velocity (m/s, positive up), yaw: yaw rate (deg/s)
    bool ExecuteJoystickAction(float x, float y, float z, float yaw);

    GpsCoord GetCurrentPosition() const;
    float GetHeading() const;
    float GetAltitudeAGL() const;

private:
    bool has_authority_ = false;
    bool initialized_ = false;
};

}  // namespace sentinel
