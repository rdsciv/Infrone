#pragma once

#include "inference/trt_engine.h"
#include "inference/detection_types.h"
#include "core/types.h"
#include <string>

namespace sentinel {

class YoloDetector {
public:
    struct Config {
        std::string engine_path;
        float confidence_threshold = 0.7f;
        float nms_iou_threshold = 0.45f;
        int input_width = 640;
        int input_height = 640;
    };

    explicit YoloDetector(Config config);
    ~YoloDetector();

    bool Initialize();
    DetectionResult Detect(const FrameData& frame);

    uint64_t TotalInferences() const { return total_inferences_; }
    double AverageInferenceMs() const;

private:
    void Preprocess(const FrameData& frame, std::vector<float>& input_buffer);
    std::vector<RawDetection> Postprocess(const std::vector<float>& output_buffer);
    std::vector<RawDetection> NonMaxSuppression(std::vector<RawDetection>& detections);

    Config config_;
    TrtEngine engine_;
    std::vector<float> input_buffer_;
    std::vector<float> output_buffer_;
    uint64_t total_inferences_ = 0;
    double total_inference_ms_ = 0.0;
};

}  // namespace sentinel
