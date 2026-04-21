#pragma once

#include <string>

namespace sentinel {

class WidgetManager {
public:
    bool Initialize();
    bool SetValue(const std::string& key, const std::string& value);

    // Convenience setters for standard display fields
    bool SetRiskScore(double score, const std::string& level);
    bool SetGridStress(const std::string& level, double gsi);
    bool SetAnomalyCount(int count);
    bool SetLastDetection(const std::string& summary);
    bool SetConnectivity(const std::string& status);

private:
    bool initialized_ = false;
};

}  // namespace sentinel
