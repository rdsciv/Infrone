#include "flight/geofence_checker.h"
#include <algorithm>
#include <cmath>
#include <spdlog/spdlog.h>

namespace sentinel {

bool GeofenceChecker::IsWithinBounds(double lat, double lon, float alt) const {
    return lat >= bounds_.min_lat && lat <= bounds_.max_lat &&
           lon >= bounds_.min_lon && lon <= bounds_.max_lon &&
           alt >= bounds_.min_alt_m && alt <= bounds_.max_alt_m;
}

bool GeofenceChecker::ValidateOrbit(const std::vector<OrbitSetpoint>& setpoints) const {
    for (const auto& sp : setpoints) {
        if (!IsWithinBounds(sp.latitude, sp.longitude, static_cast<float>(sp.altitude_m))) {
            spdlog::warn("Orbit setpoint ({:.6f}, {:.6f}, {:.1f}m) violates geofence",
                         sp.latitude, sp.longitude, sp.altitude_m);
            return false;
        }
    }
    return true;
}

float GeofenceChecker::ShrinkToFit(const GpsCoord& center, float desired_radius_m) const {
    // Compute max safe radius based on distance to nearest boundary
    double lat_margin_north = (bounds_.max_lat - center.latitude) * 111320.0;
    double lat_margin_south = (center.latitude - bounds_.min_lat) * 111320.0;
    double cos_lat = std::cos(center.latitude * M_PI / 180.0);
    double lon_margin_east = (bounds_.max_lon - center.longitude) * 111320.0 * cos_lat;
    double lon_margin_west = (center.longitude - bounds_.min_lon) * 111320.0 * cos_lat;

    double max_radius = std::min({lat_margin_north, lat_margin_south,
                                   lon_margin_east, lon_margin_west});

    if (max_radius < 5.0) {
        spdlog::warn("Cannot fit orbit: center too close to geofence boundary");
        return 0.0f;
    }

    float safe_radius = static_cast<float>(std::min(static_cast<double>(desired_radius_m),
                                                     max_radius * 0.9));

    if (safe_radius < desired_radius_m) {
        spdlog::info("Orbit radius reduced from {:.0f}m to {:.0f}m for geofence compliance",
                     desired_radius_m, safe_radius);
    }

    return safe_radius;
}

}  // namespace sentinel
