#include "inference/yolo_detector.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <spdlog/spdlog.h>

namespace sentinel {

YoloDetector::YoloDetector(Config config) : config_(std::move(config)) {}
YoloDetector::~YoloDetector() = default;

bool YoloDetector::Initialize() {
    spdlog::info("Initializing YOLOv8 thermal anomaly detector");
    spdlog::info("  Engine: {}", config_.engine_path);
    spdlog::info("  Input: {}x{}", config_.input_width, config_.input_height);
    spdlog::info("  Confidence threshold: {:.2f}", config_.confidence_threshold);

    if (!engine_.LoadEngine(config_.engine_path)) {
        spdlog::error("Failed to load TensorRT engine");
        return false;
    }

    size_t input_size = config_.input_width * config_.input_height * 3;
    input_buffer_.resize(input_size);

    // YOLOv8 output: 8400 candidates x (5 + num_classes)
    int num_classes = static_cast<int>(AnomalyClass::kCount);
    output_buffer_.resize(8400 * (5 + num_classes));

    spdlog::info("YOLOv8 detector initialized ({} classes)", num_classes);
    return true;
}

void YoloDetector::Preprocess(const FrameData& frame, std::vector<float>& input_buffer) {
    // Resize to 640x640, normalize to [0,1], NCHW layout
    // In production: CUDA kernel for zero-copy GPU preprocessing
    float scale_x = static_cast<float>(config_.input_width) / frame.width;
    float scale_y = static_cast<float>(config_.input_height) / frame.height;
    int iw = config_.input_width;
    int ih = config_.input_height;

    for (int c = 0; c < 3; c++) {
        for (int y = 0; y < ih; y++) {
            for (int x = 0; x < iw; x++) {
                int src_x = std::min(static_cast<int>(x / scale_x), static_cast<int>(frame.width - 1));
                int src_y = std::min(static_cast<int>(y / scale_y), static_cast<int>(frame.height - 1));
                int src_idx = (src_y * frame.width + src_x) * 3 + c;
                int dst_idx = c * ih * iw + y * iw + x;
                input_buffer[dst_idx] = frame.data[src_idx] / 255.0f;
            }
        }
    }
}

std::vector<RawDetection> YoloDetector::Postprocess(const std::vector<float>& output_buffer) {
    std::vector<RawDetection> detections;
    int num_classes = static_cast<int>(AnomalyClass::kCount);
    int stride = 5 + num_classes;

    for (int i = 0; i < 8400; i++) {
        const float* row = &output_buffer[i * stride];
        float obj_conf = row[4];

        int best_class = 0;
        float best_class_conf = 0.0f;
        for (int c = 0; c < num_classes; c++) {
            if (row[5 + c] > best_class_conf) {
                best_class_conf = row[5 + c];
                best_class = c;
            }
        }

        float confidence = obj_conf * best_class_conf;
        if (confidence < config_.confidence_threshold) continue;

        RawDetection det;
        det.x = row[0];
        det.y = row[1];
        det.w = row[2];
        det.h = row[3];
        det.confidence = confidence;
        det.class_id = best_class;
        detections.push_back(det);
    }

    return detections;
}

std::vector<RawDetection> YoloDetector::NonMaxSuppression(std::vector<RawDetection>& detections) {
    std::sort(detections.begin(), detections.end(),
              [](const RawDetection& a, const RawDetection& b) {
                  return a.confidence > b.confidence;
              });

    std::vector<RawDetection> result;
    std::vector<bool> suppressed(detections.size(), false);

    for (size_t i = 0; i < detections.size(); i++) {
        if (suppressed[i]) continue;
        result.push_back(detections[i]);

        for (size_t j = i + 1; j < detections.size(); j++) {
            if (suppressed[j]) continue;
            if (detections[i].class_id != detections[j].class_id) continue;

            // Compute IoU
            float x1 = std::max(detections[i].x, detections[j].x);
            float y1 = std::max(detections[i].y, detections[j].y);
            float x2 = std::min(detections[i].x + detections[i].w, detections[j].x + detections[j].w);
            float y2 = std::min(detections[i].y + detections[i].h, detections[j].y + detections[j].h);

            float intersection = std::max(0.0f, x2 - x1) * std::max(0.0f, y2 - y1);
            float union_area = detections[i].w * detections[i].h +
                               detections[j].w * detections[j].h - intersection;

            if (union_area > 0 && intersection / union_area > config_.nms_iou_threshold) {
                suppressed[j] = true;
            }
        }
    }

    return result;
}

DetectionResult YoloDetector::Detect(const FrameData& frame) {
    auto start = std::chrono::high_resolution_clock::now();

    Preprocess(frame, input_buffer_);
    engine_.Infer(input_buffer_.data(), output_buffer_.data());
    auto raw_dets = Postprocess(output_buffer_);
    auto nms_dets = NonMaxSuppression(raw_dets);

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed_ms = std::chrono::duration<double, std::milli>(end - start).count();

    DetectionResult result;
    result.frame_id = frame.frame_id;
    result.inference_time_ms = elapsed_ms;

    for (const auto& raw : nms_dets) {
        Detection det;
        det.bbox = {raw.x, raw.y, raw.w, raw.h};
        det.confidence = raw.confidence;
        det.anomaly_class = static_cast<AnomalyClass>(raw.class_id);
        det.thermal_delta_celsius = 0.0f;  // computed later by thermal processor
        det.timestamp = frame.timestamp;
        det.frame_id = frame.frame_id;
        result.detections.push_back(det);
    }

    total_inferences_++;
    total_inference_ms_ += elapsed_ms;

    if (!result.detections.empty()) {
        spdlog::info("Detected {} anomalies in frame {} ({:.1f}ms)",
                     result.detections.size(), frame.frame_id, elapsed_ms);
    }

    return result;
}

double YoloDetector::AverageInferenceMs() const {
    return total_inferences_ > 0 ? total_inference_ms_ / total_inferences_ : 0.0;
}

}  // namespace sentinel
