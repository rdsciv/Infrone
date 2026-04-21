#include "core/config_manager.h"
#include <spdlog/spdlog.h>

namespace sentinel {

bool ConfigManager::Load(const std::string& config_path) {
    try {
        YAML::Node root = YAML::LoadFile(config_path);

        if (auto n = root["thermal"]) {
            if (n["confidence_threshold"])
                config_.thermal.confidence_threshold = n["confidence_threshold"].as<float>();
            if (n["nms_iou_threshold"])
                config_.thermal.nms_iou_threshold = n["nms_iou_threshold"].as<float>();
            if (n["input_width"])
                config_.thermal.input_width = n["input_width"].as<int>();
            if (n["input_height"])
                config_.thermal.input_height = n["input_height"].as<int>();
            if (n["engine_path"])
                config_.thermal.engine_path = n["engine_path"].as<std::string>();
        }

        if (auto n = root["ercot"]) {
            if (n["api_base_url"])
                config_.ercot.api_base_url = n["api_base_url"].as<std::string>();
            if (n["api_key"])
                config_.ercot.api_key = n["api_key"].as<std::string>();
            if (n["normal_poll_interval_sec"])
                config_.ercot.normal_poll_interval_sec = n["normal_poll_interval_sec"].as<int>();
            if (n["elevated_poll_interval_sec"])
                config_.ercot.elevated_poll_interval_sec =
                    n["elevated_poll_interval_sec"].as<int>();
            if (n["emergency_poll_interval_sec"])
                config_.ercot.emergency_poll_interval_sec =
                    n["emergency_poll_interval_sec"].as<int>();
            if (n["ordc_elevated_threshold"])
                config_.ercot.ordc_elevated_threshold =
                    n["ordc_elevated_threshold"].as<double>();
            if (n["ordc_emergency_threshold"])
                config_.ercot.ordc_emergency_threshold =
                    n["ordc_emergency_threshold"].as<double>();
            if (n["reserve_emergency_mw"])
                config_.ercot.reserve_emergency_mw = n["reserve_emergency_mw"].as<double>();
        }

        if (auto n = root["risk_weights"]) {
            if (n["thermal"]) config_.risk_weights.thermal = n["thermal"].as<double>();
            if (n["grid"]) config_.risk_weights.grid = n["grid"].as<double>();
            if (n["historical"]) config_.risk_weights.historical = n["historical"].as<double>();
        }

        if (auto n = root["orbit"]) {
            if (n["trigger_risk_threshold"])
                config_.orbit.trigger_risk_threshold = n["trigger_risk_threshold"].as<double>();
            if (n["critical_radius_m"])
                config_.orbit.critical_radius_m = n["critical_radius_m"].as<float>();
            if (n["high_radius_m"])
                config_.orbit.high_radius_m = n["high_radius_m"].as<float>();
            if (n["moderate_radius_m"])
                config_.orbit.moderate_radius_m = n["moderate_radius_m"].as<float>();
            if (n["orbit_speed_mps"])
                config_.orbit.orbit_speed_mps = n["orbit_speed_mps"].as<float>();
            if (n["min_altitude_agl_m"])
                config_.orbit.min_altitude_agl_m = n["min_altitude_agl_m"].as<float>();
        }

        if (auto n = root["cloud"]) {
            if (n["mqtt_broker_url"])
                config_.cloud.mqtt_broker_url = n["mqtt_broker_url"].as<std::string>();
            if (n["flighthub_api_url"])
                config_.cloud.flighthub_api_url = n["flighthub_api_url"].as<std::string>();
            if (n["flighthub_api_key"])
                config_.cloud.flighthub_api_key = n["flighthub_api_key"].as<std::string>();
            if (n["device_sn"])
                config_.cloud.device_sn = n["device_sn"].as<std::string>();
            if (n["upload_retry_interval_sec"])
                config_.cloud.upload_retry_interval_sec =
                    n["upload_retry_interval_sec"].as<int>();
        }

        if (root["log_level"])
            config_.log_level = root["log_level"].as<std::string>();

        spdlog::info("Configuration loaded from {}", config_path);
        return true;
    } catch (const YAML::Exception& e) {
        spdlog::error("Failed to load config from {}: {}", config_path, e.what());
        return false;
    }
}

}  // namespace sentinel
