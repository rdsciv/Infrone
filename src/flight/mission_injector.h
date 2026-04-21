#pragma once

#include "core/types.h"
#include "flight/orbit_planner.h"
#include "flight/geofence_checker.h"
#include "psdk/flight_controller.h"
#include "psdk/waypoint_manager.h"
#include "psdk/gimbal_manager.h"
#include "psdk/camera_manager.h"

namespace sentinel {

class MissionInjector {
public:
    MissionInjector(FlightController& fc, WaypointManager& wp,
                    GimbalManager& gimbal, CameraManager& camera);

    bool ExecuteInvestigationOrbit(const GpsCoord& anomaly_location,
                                   RiskLevel risk_level);

    bool IsExecutingOrbit() const { return executing_orbit_; }

    void SetGeofence(const GeofenceBounds& bounds) { geofence_.SetBounds(bounds); }

private:
    bool PauseAndPrepare();
    bool FlyOrbit(const std::vector<OrbitSetpoint>& setpoints);
    bool CleanupAndResume();

    FlightController& fc_;
    WaypointManager& wp_;
    GimbalManager& gimbal_;
    CameraManager& camera_;
    OrbitPlanner planner_;
    GeofenceChecker geofence_;
    bool executing_orbit_ = false;
};

}  // namespace sentinel
