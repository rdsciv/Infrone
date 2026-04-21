#pragma once

#include "core/types.h"
#include <vector>

namespace sentinel {

class ThermalProcessor {
public:
    enum class NormalizationMode {
        kLinear,
        kHistogramEqualization,
        kAdaptive,
    };

    struct Config {
        NormalizationMode mode = NormalizationMode::kLinear;
        float min_temp_celsius = -20.0f;
        float max_temp_celsius = 150.0f;
        float ambient_temp_celsius = 25.0f;
    };

    explicit ThermalProcessor(Config config = {});

    // Normalize 16-bit radiometric thermal data to 8-bit for model input
    std::vector<uint8_t> Normalize(const uint8_t* raw_16bit, uint32_t width, uint32_t height);

    // Compute thermal delta above ambient for a detection region
    float ComputeThermalDelta(const uint8_t* raw_16bit, uint32_t width, uint32_t height,
                              const BBox& region);

    void SetAmbientTemperature(float celsius) { config_.ambient_temp_celsius = celsius; }

private:
    Config config_;
};

}  // namespace sentinel
