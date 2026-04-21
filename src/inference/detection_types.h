#pragma once

#include "core/types.h"
#include <vector>

namespace sentinel {

struct RawDetection {
    float x, y, w, h;
    float confidence;
    int class_id;
};

struct DetectionResult {
    std::vector<Detection> detections;
    uint64_t frame_id;
    double inference_time_ms;
};

}  // namespace sentinel
