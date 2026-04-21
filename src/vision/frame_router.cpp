#include "vision/frame_router.h"
#include <spdlog/spdlog.h>

namespace sentinel {

bool FrameRouter::Initialize() {
    spdlog::info("Initializing frame router...");

    thermal_decoder_.SetOutputCallback([this](FrameData frame) {
        if (!thermal_buffer_.Push(std::move(frame))) {
            spdlog::warn("Thermal frame buffer full, dropping frame");
        }
    });

    rgb_decoder_.SetOutputCallback([this](FrameData frame) {
        if (!rgb_buffer_.Push(std::move(frame))) {
            spdlog::warn("RGB frame buffer full, dropping frame");
        }
    });

    if (!thermal_decoder_.Initialize() || !rgb_decoder_.Initialize()) {
        spdlog::error("Failed to initialize decoders");
        return false;
    }

    spdlog::info("Frame router initialized");
    return true;
}

void FrameRouter::OnRawFrame(const uint8_t* data, uint32_t len, bool is_thermal) {
    if (is_thermal) {
        thermal_decoder_.Decode(data, len, true);
    } else {
        rgb_decoder_.Decode(data, len, false);
    }
}

void FrameRouter::Start() {
    running_ = true;
    spdlog::info("Frame router started");
}

void FrameRouter::Stop() {
    running_ = false;
    spdlog::info("Frame router stopped");
}

}  // namespace sentinel
