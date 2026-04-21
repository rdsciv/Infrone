#include "vision/thermal_processor.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <spdlog/spdlog.h>

namespace sentinel {

ThermalProcessor::ThermalProcessor(Config config) : config_(std::move(config)) {}

std::vector<uint8_t> ThermalProcessor::Normalize(const uint8_t* raw_16bit, uint32_t width,
                                                  uint32_t height) {
    size_t pixel_count = static_cast<size_t>(width) * height;
    std::vector<uint8_t> output(pixel_count);

    auto* raw = reinterpret_cast<const uint16_t*>(raw_16bit);

    if (config_.mode == NormalizationMode::kLinear) {
        // Map temperature range to 0-255
        float range = config_.max_temp_celsius - config_.min_temp_celsius;
        // H30T radiometric: raw value = temp * 10 + offset (simplified)
        float raw_min = (config_.min_temp_celsius + 273.15f) * 10.0f;
        float raw_range = range * 10.0f;

        for (size_t i = 0; i < pixel_count; i++) {
            float normalized = (static_cast<float>(raw[i]) - raw_min) / raw_range;
            normalized = std::clamp(normalized, 0.0f, 1.0f);
            output[i] = static_cast<uint8_t>(normalized * 255.0f);
        }
    } else if (config_.mode == NormalizationMode::kHistogramEqualization) {
        // Compute histogram
        std::array<uint32_t, 65536> hist{};
        for (size_t i = 0; i < pixel_count; i++) {
            hist[raw[i]]++;
        }

        // Cumulative distribution
        std::array<uint32_t, 65536> cdf{};
        cdf[0] = hist[0];
        for (size_t i = 1; i < 65536; i++) {
            cdf[i] = cdf[i - 1] + hist[i];
        }

        uint32_t cdf_min = 0;
        for (size_t i = 0; i < 65536; i++) {
            if (cdf[i] > 0) { cdf_min = cdf[i]; break; }
        }

        float scale = 255.0f / static_cast<float>(pixel_count - cdf_min);
        for (size_t i = 0; i < pixel_count; i++) {
            float val = static_cast<float>(cdf[raw[i]] - cdf_min) * scale;
            output[i] = static_cast<uint8_t>(std::clamp(val, 0.0f, 255.0f));
        }
    }

    return output;
}

float ThermalProcessor::ComputeThermalDelta(const uint8_t* raw_16bit, uint32_t width,
                                             uint32_t height, const BBox& region) {
    auto* raw = reinterpret_cast<const uint16_t*>(raw_16bit);

    int x0 = std::max(0, static_cast<int>(region.x));
    int y0 = std::max(0, static_cast<int>(region.y));
    int x1 = std::min(static_cast<int>(width), static_cast<int>(region.x + region.width));
    int y1 = std::min(static_cast<int>(height), static_cast<int>(region.y + region.height));

    if (x1 <= x0 || y1 <= y0) return 0.0f;

    double sum = 0.0;
    int count = 0;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            sum += raw[y * width + x];
            count++;
        }
    }

    if (count == 0) return 0.0f;

    // Convert raw average to temperature and compute delta
    // Simplified: raw / 10 - 273.15 = Celsius
    float avg_temp = static_cast<float>(sum / count) / 10.0f - 273.15f;
    return avg_temp - config_.ambient_temp_celsius;
}

}  // namespace sentinel
