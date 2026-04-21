#include "overlay/hud_elements.h"
#include <fmt/format.h>

namespace sentinel {

std::string FormatHudSummary(const HudState& state) {
    return fmt::format(
        "GRID SENTINEL | Risk: {:.2f} ({}) | Grid: {} [GSI:{:.2f}] | "
        "Anomalies: {} | FPS: {:.1f} | {}",
        state.current_risk.composite,
        RiskLevelName(state.current_risk.level),
        GridStressLevelName(state.grid_state.stress_level),
        state.grid_state.grid_stress_index,
        state.anomaly_count,
        state.detector_fps,
        state.connectivity == ConnectivityState::kConnected ? "4G OK" :
        state.connectivity == ConnectivityState::kDegraded ? "4G WEAK" : "OFFLINE"
    );
}

}  // namespace sentinel
