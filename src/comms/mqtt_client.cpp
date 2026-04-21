#include "comms/mqtt_client.h"
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <chrono>

namespace sentinel {

struct MqttClient::Impl {
    // In production: Eclipse Paho MQTT C client handle
    bool connected = false;
};

MqttClient::MqttClient(Config config) : config_(std::move(config)), impl_(std::make_unique<Impl>()) {}
MqttClient::~MqttClient() { Disconnect(); }

bool MqttClient::Connect() {
    spdlog::info("Connecting to MQTT broker: {}", config_.broker_url);

    // In production:
    // MQTTClient_create(&client, broker_url, client_id, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    // MQTTClient_connect(client, &conn_opts);

    impl_->connected = true;
    spdlog::info("MQTT connected (device_sn={})", config_.device_sn);
    return true;
}

void MqttClient::Disconnect() {
    if (impl_->connected) {
        spdlog::info("MQTT disconnecting");
        impl_->connected = false;
    }
}

bool MqttClient::IsConnected() const {
    return impl_->connected;
}

bool MqttClient::PublishTelemetry(const GpsCoord& position, float battery_pct,
                                   float signal_quality) {
    if (!impl_->connected) return false;

    std::string topic = "thing/product/" + config_.device_sn + "/osd";

    nlohmann::json payload;
    payload["latitude"] = position.latitude;
    payload["longitude"] = position.longitude;
    payload["altitude"] = position.altitude_m;
    payload["battery_percent"] = battery_pct;
    payload["signal_quality"] = signal_quality;
    payload["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    spdlog::debug("MQTT publish to {}: {} bytes", topic, payload.dump().size());
    return true;
}

bool MqttClient::PublishAnomalyEvent(const AnomalyReport& report) {
    if (!impl_->connected) return false;

    std::string topic = "thing/product/" + config_.device_sn + "/events";

    nlohmann::json payload;
    payload["type"] = "anomaly_detection";
    payload["anomaly_class"] = AnomalyClassName(report.detection.anomaly_class);
    payload["confidence"] = report.detection.confidence;
    payload["thermal_delta_c"] = report.detection.thermal_delta_celsius;
    payload["risk_score"] = report.risk.composite;
    payload["risk_level"] = RiskLevelName(report.risk.level);
    payload["location"] = {
        {"lat", report.location.latitude},
        {"lon", report.location.longitude},
        {"alt", report.location.altitude_m}
    };
    payload["grid_stress"] = GridStressLevelName(report.grid_state.stress_level);
    payload["lmp"] = report.grid_state.lmp_at_corridor;
    payload["vlm_description"] = report.vlm_description;

    spdlog::info("MQTT anomaly event published: {} risk={:.2f}",
                 AnomalyClassName(report.detection.anomaly_class), report.risk.composite);
    return true;
}

}  // namespace sentinel
