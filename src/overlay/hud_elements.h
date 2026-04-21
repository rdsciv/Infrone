#pragma once

#include "core/types.h"
#include <string>

namespace sentinel {

struct HudState {
    RiskScore current_risk{};
    GridStressState grid_state{};
    int anomaly_count = 0;
    std::string last_vlm_description;
    ConnectivityState connectivity = ConnectivityState::kDisconnected;
    double detector_fps = 0.0;
    uint64_t frames_processed = 0;
};

std::string FormatHudSummary(const HudState& state);

}  // namespace sentinel
