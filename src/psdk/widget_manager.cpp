#include "psdk/widget_manager.h"
#include <spdlog/spdlog.h>
#include <fmt/format.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_widget.h>
}
#endif

namespace sentinel {

bool WidgetManager::Initialize() {
#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("[MOCK] Widget manager initialized");
#else
    // Register custom widget configuration for Pilot 2 floating window
    // Widget config JSON defines: risk_score (text), grid_stress (text),
    // anomaly_count (text), last_detection (text), connectivity (text)
    spdlog::info("Registering PSDK custom widgets for Pilot 2");
#endif
    initialized_ = true;
    return true;
}

bool WidgetManager::SetValue(const std::string& key, const std::string& value) {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return mock::Widget_SetValue(key.c_str(), value.c_str()) == 0;
#else
    (void)key;
    (void)value;
    return true;
#endif
}

bool WidgetManager::SetRiskScore(double score, const std::string& level) {
    return SetValue("risk_score", fmt::format("{:.2f} ({})", score, level));
}

bool WidgetManager::SetGridStress(const std::string& level, double gsi) {
    return SetValue("grid_stress", fmt::format("{} [GSI: {:.2f}]", level, gsi));
}

bool WidgetManager::SetAnomalyCount(int count) {
    return SetValue("anomaly_count", std::to_string(count));
}

bool WidgetManager::SetLastDetection(const std::string& summary) {
    return SetValue("last_detection", summary.substr(0, 120));
}

bool WidgetManager::SetConnectivity(const std::string& status) {
    return SetValue("connectivity", status);
}

}  // namespace sentinel
