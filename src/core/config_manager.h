#pragma once

#include <string>
#include <yaml-cpp/yaml.h>

namespace sentinel {

struct ThermalConfig {
    float confidence_threshold = 0.7f;
    float nms_iou_threshold = 0.45f;
    int input_width = 640;
    int input_height = 640;
    std::string engine_path = "models/yolov8_thermal.engine";
};

struct ErcotConfig {
    std::string api_base_url = "https://api.ercot.com/api/public-reports";
    std::string api_key;
    int normal_poll_interval_sec = 300;
    int elevated_poll_interval_sec = 120;
    int emergency_poll_interval_sec = 60;
    double ordc_elevated_threshold = 0.0;
    double ordc_emergency_threshold = 1000.0;
    double reserve_emergency_mw = 3000.0;
};

struct RiskWeights {
    double thermal = 0.5;
    double grid = 0.3;
    double historical = 0.2;
};

struct OrbitConfig {
    double trigger_risk_threshold = 0.6;
    float critical_radius_m = 15.0f;
    float high_radius_m = 25.0f;
    float moderate_radius_m = 40.0f;
    float orbit_speed_mps = 3.0f;
    float min_altitude_agl_m = 20.0f;
};

struct CloudConfig {
    std::string mqtt_broker_url;
    std::string flighthub_api_url;
    std::string flighthub_api_key;
    std::string device_sn;
    int upload_retry_interval_sec = 30;
};

struct AppConfig {
    ThermalConfig thermal;
    ErcotConfig ercot;
    RiskWeights risk_weights;
    OrbitConfig orbit;
    CloudConfig cloud;
    std::string log_level = "info";
};

class ConfigManager {
public:
    bool Load(const std::string& config_path);
    const AppConfig& Get() const { return config_; }

private:
    AppConfig config_;
};

}  // namespace sentinel
