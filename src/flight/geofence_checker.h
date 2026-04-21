#pragma once

#include "core/types.h"
#include "flight/orbit_planner.h"
#include <vector>

namespace sentinel {

struct GeofenceBounds {
    double min_lat, max_lat;
    double min_lon, max_lon;
    float min_alt_m, max_alt_m;
};

class GeofenceChecker {
public:
    void SetBounds(const GeofenceBounds& bounds) { bounds_ = bounds; }

    bool IsWithinBounds(double lat, double lon, float alt) const;
    bool ValidateOrbit(const std::vector<OrbitSetpoint>& setpoints) const;

    // Returns a reduced radius that keeps the orbit within bounds, or 0 if impossible
    float ShrinkToFit(const GpsCoord& center, float desired_radius_m) const;

private:
    GeofenceBounds bounds_{29.0, 32.0, -99.0, -96.0, 10.0f, 120.0f};
};

}  // namespace sentinel
