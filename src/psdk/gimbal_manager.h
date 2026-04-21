#pragma once

namespace sentinel {

class GimbalManager {
public:
    bool Initialize();
    bool SetAngle(float pitch_deg, float roll_deg, float yaw_deg);
    bool PointAt(double target_lat, double target_lon, double target_alt,
                 double drone_lat, double drone_lon, double drone_alt);

private:
    bool initialized_ = false;
};

}  // namespace sentinel
