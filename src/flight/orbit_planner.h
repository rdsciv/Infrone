#pragma once

#include "core/types.h"
#include <vector>

namespace sentinel {

struct OrbitSetpoint {
    double latitude;
    double longitude;
    double altitude_m;
    float heading_deg;
    float gimbal_pitch_deg;
    float gimbal_yaw_deg;
    bool capture_photo;
};

class OrbitPlanner {
public:
    OrbitParams ComputeOrbitParams(const GpsCoord& anomaly_location, RiskLevel risk_level,
                                   float current_altitude_m, float min_altitude_m = 20.0f);

    std::vector<OrbitSetpoint> GenerateSetpoints(const OrbitParams& params,
                                                  float sample_rate_hz = 10.0f);

    static constexpr float kCriticalRadius = 15.0f;
    static constexpr float kHighRadius = 25.0f;
    static constexpr float kModerateRadius = 40.0f;
};

}  // namespace sentinel
