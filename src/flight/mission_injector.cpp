#include "flight/mission_injector.h"
#include "core/event_bus.h"
#include <chrono>
#include <spdlog/spdlog.h>
#include <thread>

namespace sentinel {

MissionInjector::MissionInjector(FlightController& fc, WaypointManager& wp,
                                  GimbalManager& gimbal, CameraManager& camera)
    : fc_(fc), wp_(wp), gimbal_(gimbal), camera_(camera) {}

bool MissionInjector::ExecuteInvestigationOrbit(const GpsCoord& anomaly_location,
                                                  RiskLevel risk_level) {
    if (executing_orbit_) {
        spdlog::warn("Already executing an investigation orbit");
        return false;
    }

    spdlog::info("Starting investigation orbit at ({:.6f}, {:.6f}) risk={}",
                 anomaly_location.latitude, anomaly_location.longitude,
                 RiskLevelName(risk_level));

    executing_orbit_ = true;

    // 1. Compute orbit parameters
    float current_alt = fc_.GetAltitudeAGL();
    auto params = planner_.ComputeOrbitParams(anomaly_location, risk_level, current_alt);

    // Check geofence
    float safe_radius = geofence_.ShrinkToFit(anomaly_location, params.radius_m);
    if (safe_radius <= 0) {
        spdlog::error("Cannot execute orbit: geofence violation");
        executing_orbit_ = false;
        return false;
    }
    params.radius_m = safe_radius;

    // 2. Generate setpoints
    auto setpoints = planner_.GenerateSetpoints(params);
    if (!geofence_.ValidateOrbit(setpoints)) {
        spdlog::error("Generated orbit violates geofence after shrinking");
        executing_orbit_ = false;
        return false;
    }

    // 3. Pause waypoint mission and prepare
    if (!PauseAndPrepare()) {
        executing_orbit_ = false;
        return false;
    }

    // 4. Fly the orbit
    bool orbit_success = FlyOrbit(setpoints);

    // 5. Cleanup and resume
    CleanupAndResume();

    executing_orbit_ = false;

    EventBus::Instance().Publish(EventBus::kOrbitCompleted, anomaly_location);

    spdlog::info("Investigation orbit {} at ({:.6f}, {:.6f})",
                 orbit_success ? "completed" : "aborted",
                 anomaly_location.latitude, anomaly_location.longitude);

    return orbit_success;
}

bool MissionInjector::PauseAndPrepare() {
    if (!wp_.PauseMission()) {
        spdlog::error("Failed to pause waypoint mission");
        return false;
    }

    if (!fc_.ObtainJoystickAuthority()) {
        spdlog::error("Failed to obtain joystick authority");
        wp_.ResumeMission();
        return false;
    }

    return true;
}

bool MissionInjector::FlyOrbit(const std::vector<OrbitSetpoint>& setpoints) {
    auto interval = std::chrono::milliseconds(100);  // 10 Hz setpoint rate

    for (size_t i = 0; i < setpoints.size(); i++) {
        const auto& sp = setpoints[i];

        // Compute velocity vector toward next setpoint
        auto current = fc_.GetCurrentPosition();
        double dlat = (sp.latitude - current.latitude) * 111320.0;
        double dlon = (sp.longitude - current.longitude) * 111320.0 *
                      std::cos(current.latitude * M_PI / 180.0);
        double dalt = sp.altitude_m - current.altitude_m;

        float vx = static_cast<float>(dlon * 2.0);  // proportional control
        float vy = static_cast<float>(dlat * 2.0);
        float vz = static_cast<float>(dalt * 2.0);

        // Yaw rate toward desired heading
        float heading_error = sp.heading_deg - fc_.GetHeading();
        if (heading_error > 180.0f) heading_error -= 360.0f;
        if (heading_error < -180.0f) heading_error += 360.0f;
        float yaw_rate = heading_error * 2.0f;

        fc_.ExecuteJoystickAction(vx, vy, vz, yaw_rate);

        // Gimbal tracking
        gimbal_.SetAngle(sp.gimbal_pitch_deg, 0.0f, sp.gimbal_yaw_deg);

        // Capture at cardinal points
        if (sp.capture_photo) {
            camera_.CapturePhoto("");
        }

        std::this_thread::sleep_for(interval);
    }

    return true;
}

bool MissionInjector::CleanupAndResume() {
    fc_.ReleaseJoystickAuthority();
    wp_.ResumeMission();
    return true;
}

}  // namespace sentinel
