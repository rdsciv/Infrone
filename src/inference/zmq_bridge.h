#pragma once

#include "inference/detection_types.h"
#include "core/types.h"
#include <memory>
#include <string>

namespace sentinel {

class ZmqBridge {
public:
    struct Config {
        std::string push_endpoint = "ipc:///tmp/grid_sentinel_vlm.sock";
        std::string sub_endpoint = "ipc:///tmp/grid_sentinel_vlm_result.sock";
        int send_timeout_ms = 1000;
    };

    explicit ZmqBridge(Config config = {});
    ~ZmqBridge();

    ZmqBridge(const ZmqBridge&) = delete;
    ZmqBridge& operator=(const ZmqBridge&) = delete;

    bool Initialize();
    void Shutdown();

    // Send flagged frame + detections to Python VLM server
    bool SendFlaggedFrame(const FrameData& thermal_frame, const FrameData& rgb_frame,
                          const DetectionResult& detections, const GpsCoord& location);

    // Non-blocking check for VLM description results
    struct VlmResult {
        uint64_t frame_id;
        std::string description;
    };
    bool TryReceiveResult(VlmResult& result);

private:
    Config config_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace sentinel
