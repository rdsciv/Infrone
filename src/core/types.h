#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace sentinel {

using Timestamp = std::chrono::system_clock::time_point;

struct GpsCoord {
    double latitude;
    double longitude;
    double altitude_m;
};

struct BBox {
    float x;
    float y;
    float width;
    float height;
};

enum class AnomalyClass : uint8_t {
    kHotspot = 0,
    kDamagedInsulator,
    kOilLeak,
    kVegetationEncroachment,
    kConductorSag,
    kCoronaDischarge,
    kCount
};

inline const char* AnomalyClassName(AnomalyClass c) {
    static const char* names[] = {
        "hotspot", "damaged_insulator", "oil_leak",
        "vegetation_encroachment", "conductor_sag", "corona_discharge",
    };
    auto idx = static_cast<size_t>(c);
    return idx < static_cast<size_t>(AnomalyClass::kCount) ? names[idx] : "unknown";
}

struct Detection {
    BBox bbox;
    float confidence;
    AnomalyClass anomaly_class;
    float thermal_delta_celsius;
    Timestamp timestamp;
    uint64_t frame_id;
};

enum class GridStressLevel : uint8_t {
    kNormal = 0,
    kWatch,
    kAdvisory,
    kEmergency,
};

inline const char* GridStressLevelName(GridStressLevel l) {
    static const char* names[] = {"NORMAL", "WATCH", "ADVISORY", "EMERGENCY"};
    return names[static_cast<size_t>(l)];
}

struct GridStressState {
    Timestamp timestamp;
    double system_demand_mw;
    double capacity_mw;
    double operating_reserve_mw;
    double ordc_price_adder;
    double lmp_at_corridor;
    std::string settlement_point;
    GridStressLevel stress_level;
    double grid_stress_index;
};

enum class RiskLevel : uint8_t {
    kLow = 0,
    kModerate,
    kHigh,
    kCritical,
};

inline const char* RiskLevelName(RiskLevel l) {
    static const char* names[] = {"LOW", "MODERATE", "HIGH", "CRITICAL"};
    return names[static_cast<size_t>(l)];
}

struct RiskScore {
    double composite;
    double thermal_component;
    double grid_component;
    double historical_component;
    RiskLevel level;

    static RiskLevel LevelFromScore(double score) {
        if (score >= 0.8) return RiskLevel::kCritical;
        if (score >= 0.6) return RiskLevel::kHigh;
        if (score >= 0.3) return RiskLevel::kModerate;
        return RiskLevel::kLow;
    }
};

struct AnomalyReport {
    Detection detection;
    GpsCoord location;
    RiskScore risk;
    GridStressState grid_state;
    std::string vlm_description;
    std::string thermal_image_path;
    std::string rgb_image_path;
    Timestamp report_time;
};

struct OrbitParams {
    GpsCoord center;
    float radius_m;
    float altitude_m;
    float speed_mps;
    float duration_deg;
    bool capture_at_cardinal_points;
};

enum class ConnectivityState : uint8_t {
    kConnected = 0,
    kDegraded,
    kDisconnected,
};

struct FrameData {
    std::vector<uint8_t> data;
    uint64_t frame_id;
    uint32_t width;
    uint32_t height;
    Timestamp timestamp;
    bool is_thermal;
};

}  // namespace sentinel
