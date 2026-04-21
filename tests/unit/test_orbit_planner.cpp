#include <gtest/gtest.h>
#include "flight/orbit_planner.h"
#include <cmath>

using namespace sentinel;

TEST(OrbitPlannerTest, CriticalRiskGetsSmallRadius) {
    OrbitPlanner planner;
    GpsCoord center{30.267, -97.743, 50.0};
    auto params = planner.ComputeOrbitParams(center, RiskLevel::kCritical, 50.0f);

    EXPECT_FLOAT_EQ(params.radius_m, OrbitPlanner::kCriticalRadius);
    EXPECT_FLOAT_EQ(params.duration_deg, 360.0f);
    EXPECT_TRUE(params.capture_at_cardinal_points);
}

TEST(OrbitPlannerTest, ModerateRiskGetsLargeRadius) {
    OrbitPlanner planner;
    GpsCoord center{30.267, -97.743, 50.0};
    auto params = planner.ComputeOrbitParams(center, RiskLevel::kModerate, 50.0f);

    EXPECT_FLOAT_EQ(params.radius_m, OrbitPlanner::kModerateRadius);
    EXPECT_FLOAT_EQ(params.duration_deg, 180.0f);
    EXPECT_FALSE(params.capture_at_cardinal_points);
}

TEST(OrbitPlannerTest, AltitudeRespectMinimum) {
    OrbitPlanner planner;
    GpsCoord center{30.267, -97.743, 50.0};
    auto params = planner.ComputeOrbitParams(center, RiskLevel::kHigh, 10.0f, 20.0f);

    EXPECT_GE(params.altitude_m, 20.0f);
}

TEST(OrbitPlannerTest, GenerateSetpointsNonEmpty) {
    OrbitPlanner planner;
    GpsCoord center{30.267, -97.743, 50.0};
    auto params = planner.ComputeOrbitParams(center, RiskLevel::kHigh, 50.0f);
    auto setpoints = planner.GenerateSetpoints(params);

    EXPECT_GT(setpoints.size(), 4);

    // All setpoints should be roughly radius distance from center
    for (const auto& sp : setpoints) {
        double dlat = (sp.latitude - center.latitude) * 111320.0;
        double dlon = (sp.longitude - center.longitude) * 111320.0 *
                      std::cos(center.latitude * M_PI / 180.0);
        double dist = std::sqrt(dlat * dlat + dlon * dlon);
        EXPECT_NEAR(dist, params.radius_m, params.radius_m * 0.1);
    }
}

TEST(OrbitPlannerTest, FullOrbitReturnsToStart) {
    OrbitPlanner planner;
    GpsCoord center{30.267, -97.743, 50.0};
    OrbitParams params;
    params.center = center;
    params.radius_m = 25.0f;
    params.altitude_m = 50.0f;
    params.speed_mps = 3.0f;
    params.duration_deg = 360.0f;
    params.capture_at_cardinal_points = false;

    auto setpoints = planner.GenerateSetpoints(params);

    // First and last setpoints should be close to each other for a full orbit
    auto& first = setpoints.front();
    auto& last = setpoints.back();
    double dlat = (first.latitude - last.latitude) * 111320.0;
    double dlon = (first.longitude - last.longitude) * 111320.0;
    double dist = std::sqrt(dlat * dlat + dlon * dlon);
    EXPECT_LT(dist, 3.0);  // within 3 meters
}
