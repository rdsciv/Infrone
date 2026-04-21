#include "inference/zmq_bridge.h"
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>
#include <zmq.h>
#include <cstring>

namespace sentinel {

struct ZmqBridge::Impl {
    void* context = nullptr;
    void* push_socket = nullptr;
    void* sub_socket = nullptr;
};

ZmqBridge::ZmqBridge(Config config) : config_(std::move(config)), impl_(std::make_unique<Impl>()) {}

ZmqBridge::~ZmqBridge() { Shutdown(); }

bool ZmqBridge::Initialize() {
    impl_->context = zmq_ctx_new();
    if (!impl_->context) {
        spdlog::error("Failed to create ZMQ context");
        return false;
    }

    // PUSH socket: send flagged frames to VLM server
    impl_->push_socket = zmq_socket(impl_->context, ZMQ_PUSH);
    if (!impl_->push_socket) {
        spdlog::error("Failed to create ZMQ PUSH socket");
        return false;
    }
    zmq_setsockopt(impl_->push_socket, ZMQ_SNDTIMEO, &config_.send_timeout_ms, sizeof(int));
    if (zmq_bind(impl_->push_socket, config_.push_endpoint.c_str()) != 0) {
        spdlog::error("Failed to bind PUSH socket to {}", config_.push_endpoint);
        return false;
    }

    // SUB socket: receive VLM description results
    impl_->sub_socket = zmq_socket(impl_->context, ZMQ_SUB);
    if (!impl_->sub_socket) {
        spdlog::error("Failed to create ZMQ SUB socket");
        return false;
    }
    zmq_setsockopt(impl_->sub_socket, ZMQ_SUBSCRIBE, "", 0);
    if (zmq_connect(impl_->sub_socket, config_.sub_endpoint.c_str()) != 0) {
        spdlog::error("Failed to connect SUB socket to {}", config_.sub_endpoint);
        return false;
    }

    spdlog::info("ZMQ bridge initialized (push={}, sub={})",
                 config_.push_endpoint, config_.sub_endpoint);
    return true;
}

void ZmqBridge::Shutdown() {
    if (impl_->push_socket) { zmq_close(impl_->push_socket); impl_->push_socket = nullptr; }
    if (impl_->sub_socket) { zmq_close(impl_->sub_socket); impl_->sub_socket = nullptr; }
    if (impl_->context) { zmq_ctx_destroy(impl_->context); impl_->context = nullptr; }
}

bool ZmqBridge::SendFlaggedFrame(const FrameData& thermal_frame, const FrameData& rgb_frame,
                                  const DetectionResult& detections, const GpsCoord& location) {
    if (!impl_->push_socket) return false;

    nlohmann::json msg;
    msg["frame_id"] = thermal_frame.frame_id;
    msg["width"] = thermal_frame.width;
    msg["height"] = thermal_frame.height;
    msg["location"] = {
        {"lat", location.latitude},
        {"lon", location.longitude},
        {"alt", location.altitude_m}
    };

    nlohmann::json dets = nlohmann::json::array();
    for (const auto& d : detections.detections) {
        dets.push_back({
            {"class", AnomalyClassName(d.anomaly_class)},
            {"confidence", d.confidence},
            {"thermal_delta", d.thermal_delta_celsius},
            {"bbox", {d.bbox.x, d.bbox.y, d.bbox.width, d.bbox.height}}
        });
    }
    msg["detections"] = dets;

    std::string payload = msg.dump();

    // Send metadata frame
    zmq_msg_t meta_msg;
    zmq_msg_init_size(&meta_msg, payload.size());
    std::memcpy(zmq_msg_data(&meta_msg), payload.data(), payload.size());
    int rc = zmq_msg_send(&meta_msg, impl_->push_socket, ZMQ_SNDMORE);
    if (rc == -1) {
        zmq_msg_close(&meta_msg);
        spdlog::warn("Failed to send VLM metadata frame");
        return false;
    }

    // Send thermal image data
    zmq_msg_t thermal_msg;
    zmq_msg_init_size(&thermal_msg, thermal_frame.data.size());
    std::memcpy(zmq_msg_data(&thermal_msg), thermal_frame.data.data(), thermal_frame.data.size());
    rc = zmq_msg_send(&thermal_msg, impl_->push_socket, ZMQ_SNDMORE);
    if (rc == -1) {
        zmq_msg_close(&thermal_msg);
        return false;
    }

    // Send RGB image data
    zmq_msg_t rgb_msg;
    zmq_msg_init_size(&rgb_msg, rgb_frame.data.size());
    std::memcpy(zmq_msg_data(&rgb_msg), rgb_frame.data.data(), rgb_frame.data.size());
    rc = zmq_msg_send(&rgb_msg, impl_->push_socket, 0);
    if (rc == -1) {
        zmq_msg_close(&rgb_msg);
        return false;
    }

    spdlog::debug("Sent flagged frame {} to VLM ({} detections)",
                  thermal_frame.frame_id, detections.detections.size());
    return true;
}

bool ZmqBridge::TryReceiveResult(VlmResult& result) {
    if (!impl_->sub_socket) return false;

    zmq_msg_t msg;
    zmq_msg_init(&msg);

    int rc = zmq_msg_recv(&msg, impl_->sub_socket, ZMQ_DONTWAIT);
    if (rc == -1) {
        zmq_msg_close(&msg);
        return false;
    }

    std::string payload(static_cast<char*>(zmq_msg_data(&msg)), zmq_msg_size(&msg));
    zmq_msg_close(&msg);

    auto json = nlohmann::json::parse(payload, nullptr, false);
    if (json.is_discarded()) return false;

    result.frame_id = json.value("frame_id", uint64_t{0});
    result.description = json.value("description", "");
    return true;
}

}  // namespace sentinel
