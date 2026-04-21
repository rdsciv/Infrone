#pragma once

#include "core/types.h"
#include <memory>
#include <string>

namespace sentinel {

class MqttClient {
public:
    struct Config {
        std::string broker_url;
        std::string client_id;
        std::string device_sn;
        int keepalive_sec = 60;
    };

    explicit MqttClient(Config config);
    ~MqttClient();

    bool Connect();
    void Disconnect();
    bool IsConnected() const;

    bool PublishTelemetry(const GpsCoord& position, float battery_pct, float signal_quality);
    bool PublishAnomalyEvent(const AnomalyReport& report);

private:
    Config config_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace sentinel
