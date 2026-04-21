#include "overlay/widget_renderer.h"
#include <spdlog/spdlog.h>

namespace sentinel {

WidgetRenderer::WidgetRenderer(WidgetManager& widget_mgr) : widget_mgr_(widget_mgr) {}

void WidgetRenderer::UpdateRiskDisplay(const RiskScore& score) {
    widget_mgr_.SetRiskScore(score.composite, RiskLevelName(score.level));
}

void WidgetRenderer::UpdateGridStress(const GridStressState& state) {
    widget_mgr_.SetGridStress(GridStressLevelName(state.stress_level),
                               state.grid_stress_index);
}

void WidgetRenderer::UpdateAnomalyCount(int count) {
    anomaly_count_ = count;
    widget_mgr_.SetAnomalyCount(count);
}

void WidgetRenderer::UpdateVlmDescription(const std::string& description) {
    widget_mgr_.SetLastDetection(description);
}

void WidgetRenderer::UpdateConnectivity(ConnectivityState state) {
    const char* status = "UNKNOWN";
    switch (state) {
        case ConnectivityState::kConnected: status = "4G OK"; break;
        case ConnectivityState::kDegraded: status = "4G WEAK"; break;
        case ConnectivityState::kDisconnected: status = "OFFLINE"; break;
    }
    widget_mgr_.SetConnectivity(status);
}

}  // namespace sentinel
