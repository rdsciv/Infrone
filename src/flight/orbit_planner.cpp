#include "flight/orbit_planner.h"
#include <cmath>
#include <spdlog/spdlog.h>

namespace sentinel {

static constexpr double kDegToRad = M_PI / 180.0;
static constexpr double kRadToDeg = 180.0 / M_PI;
static constexpr double kEarthRadius = 6371000.0;

OrbitParams OrbitPlanner::ComputeOrbitParams(const GpsCoord& anomaly_location,
                                              RiskLevel risk_level,
                                              float current_altitude_m,
                                              float min_altitude_m) {
    OrbitParams params;
    params.center = anomaly_location;

    switch (risk_level) {
        case RiskLevel::kCritical:
            params.radius_m = kCriticalRadius;
            params.speed_mps = 2.0f;
            params.duration_deg = 360.0f;
            break;
        case RiskLevel::kHigh:
            params.radius_m = kHighRadius;
            params.speed_mps = 3.0f;
            params.duration_deg = 360.0f;
            break;
        case RiskLevel::kModerate:
            params.radius_m = kModerateRadius;
            params.speed_mps = 4.0f;
            params.duration_deg = 180.0f;
            break;
        default:
            params.radius_m = kModerateRadius;
            params.speed_mps = 4.0f;
            params.duration_deg = 90.0f;
            break;
    }

    params.altitude_m = std::max(current_altitude_m, min_altitude_m);
    params.capture_at_cardinal_points = (risk_level == RiskLevel::kCritical ||
                                          risk_level == RiskLevel::kHigh);

    spdlog::info("Orbit planned: radius={:.0f}m, alt={:.0f}m, arc={:.0f}deg, speed={:.1f}m/s",
                 params.radius_m, params.altitude_m, params.duration_deg, params.speed_mps);

    return params;
}

std::vector<OrbitSetpoint> OrbitPlanner::GenerateSetpoints(const OrbitParams& params,
                                                            float sample_rate_hz) {
    std::vector<OrbitSetpoint> setpoints;

    // Circumference of the orbit arc
    double arc_length = 2.0 * M_PI * params.radius_m * (params.duration_deg / 360.0);
    double orbit_duration_sec = arc_length / params.speed_mps;
    int num_samples = static_cast<int>(orbit_duration_sec * sample_rate_hz);
    if (num_samples < 4) num_samples = 4;

    double angular_step = (params.duration_deg * kDegToRad) / num_samples;
    double center_lat_rad = params.center.latitude * kDegToRad;
    double center_lon_rad = params.center.longitude * kDegToRad;
    double angular_radius = params.radius_m / kEarthRadius;

    for (int i = 0; i <= num_samples; i++) {
        double bearing = i * angular_step;

        // Compute point on circle around center
        double lat = std::asin(
            std::sin(center_lat_rad) * std::cos(angular_radius) +
            std::cos(center_lat_rad) * std::sin(angular_radius) * std::cos(bearing));
        double lon = center_lon_rad + std::atan2(
            std::sin(bearing) * std::sin(angular_radius) * std::cos(center_lat_rad),
            std::cos(angular_radius) - std::sin(center_lat_rad) * std::sin(lat));

        // Heading: always face the center (inward-facing orbit)
        double heading = bearing * kRadToDeg + 180.0;
        if (heading >= 360.0) heading -= 360.0;

        // Gimbal: pitch down to look at target, yaw toward center
        float dist_to_center = params.radius_m;
        float height_diff = params.altitude_m - static_cast<float>(params.center.altitude_m);
        float gimbal_pitch = -static_cast<float>(std::atan2(height_diff, dist_to_center) * kRadToDeg);

        // Capture at cardinal points (0, 90, 180, 270 degrees)
        double bearing_deg = i * angular_step * kRadToDeg;
        bool capture = params.capture_at_cardinal_points &&
                       (std::fmod(bearing_deg + 0.5, 90.0) < 1.0);

        OrbitSetpoint sp;
        sp.latitude = lat * kRadToDeg;
        sp.longitude = lon * kRadToDeg;
        sp.altitude_m = params.altitude_m;
        sp.heading_deg = static_cast<float>(heading);
        sp.gimbal_pitch_deg = gimbal_pitch;
        sp.gimbal_yaw_deg = 0.0f;  // relative to heading
        sp.capture_photo = capture;
        setpoints.push_back(sp);
    }

    spdlog::info("Generated {} orbit setpoints over {:.1f}s", setpoints.size(), orbit_duration_sec);
    return setpoints;
}

}  // namespace sentinel
