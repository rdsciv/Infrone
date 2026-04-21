#include "comms/data_sync.h"
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <chrono>
#include <queue>

namespace sentinel {

struct DataSync::Impl {
    // In production: SQLite WAL-backed persistent queue
    // For simulation: in-memory queue
    std::queue<std::string> pending_uploads;
    int total_uploaded = 0;
};

DataSync::DataSync(Config config) : config_(std::move(config)), impl_(std::make_unique<Impl>()) {}
DataSync::~DataSync() = default;

bool DataSync::Initialize() {
    spdlog::info("Data sync initialized (db={})", config_.db_path);
    return true;
}

bool DataSync::QueueFinding(const AnomalyReport& report) {
    nlohmann::json finding;
    finding["finding_id"] = std::to_string(report.detection.frame_id);
    finding["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        report.report_time.time_since_epoch()).count();
    finding["location"] = {
        {"lat", report.location.latitude},
        {"lon", report.location.longitude},
        {"alt_agl_m", report.location.altitude_m}
    };
    finding["anomaly"] = {
        {"class", AnomalyClassName(report.detection.anomaly_class)},
        {"confidence", report.detection.confidence},
        {"thermal_delta_c", report.detection.thermal_delta_celsius},
        {"vlm_description", report.vlm_description},
        {"risk_score", report.risk.composite},
        {"risk_level", RiskLevelName(report.risk.level)}
    };
    finding["grid_context"] = {
        {"settlement_point", report.grid_state.settlement_point},
        {"lmp_usd_mwh", report.grid_state.lmp_at_corridor},
        {"grid_stress", GridStressLevelName(report.grid_state.stress_level)},
        {"operating_reserve_mw", report.grid_state.operating_reserve_mw}
    };
    finding["media"] = {
        {"thermal_image_path", report.thermal_image_path},
        {"rgb_image_path", report.rgb_image_path}
    };

    impl_->pending_uploads.push(finding.dump());
    spdlog::info("Finding queued for upload (pending={})", impl_->pending_uploads.size());
    return true;
}

int DataSync::DrainQueue() {
    int uploaded = 0;
    while (!impl_->pending_uploads.empty()) {
        // In production: HTTP POST to FlightHub 2 API
        auto& payload = impl_->pending_uploads.front();
        spdlog::debug("Uploading finding ({} bytes)", payload.size());
        impl_->pending_uploads.pop();
        uploaded++;
    }

    if (uploaded > 0) {
        impl_->total_uploaded += uploaded;
        spdlog::info("Drained {} findings from upload queue (total={})",
                     uploaded, impl_->total_uploaded);
    }
    return uploaded;
}

int DataSync::PendingCount() const {
    return static_cast<int>(impl_->pending_uploads.size());
}

}  // namespace sentinel
