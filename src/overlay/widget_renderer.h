#pragma once

#include "core/types.h"
#include "psdk/widget_manager.h"

namespace sentinel {

class WidgetRenderer {
public:
    explicit WidgetRenderer(WidgetManager& widget_mgr);

    void UpdateRiskDisplay(const RiskScore& score);
    void UpdateGridStress(const GridStressState& state);
    void UpdateAnomalyCount(int count);
    void UpdateVlmDescription(const std::string& description);
    void UpdateConnectivity(ConnectivityState state);

private:
    WidgetManager& widget_mgr_;
    int anomaly_count_ = 0;
};

}  // namespace sentinel
