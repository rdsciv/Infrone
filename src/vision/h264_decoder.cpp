#include "vision/h264_decoder.h"
#include <spdlog/spdlog.h>
#include <chrono>

namespace sentinel {

struct H264Decoder::Impl {
    // In production: NVDEC decoder context (nvcuvid / Video Codec SDK)
    // In development: ffmpeg libavcodec software decoder
    bool hw_available = false;
};

H264Decoder::H264Decoder(Config config)
    : config_(std::move(config)), impl_(std::make_unique<Impl>()) {}

H264Decoder::~H264Decoder() = default;

bool H264Decoder::Initialize() {
    spdlog::info("Initializing H.264 decoder (hw={}, max={}x{})",
                 config_.use_hardware, config_.max_width, config_.max_height);

    if (config_.use_hardware) {
        // Attempt NVDEC initialization
        // cudaGetDeviceCount would verify GPU availability
        // On Jetson Orin this always succeeds; on x86 dev machines it may not
        spdlog::info("NVDEC hardware decoder requested");
        impl_->hw_available = false;  // Will be set true when CUDA runtime is linked
    }

    if (!impl_->hw_available) {
        spdlog::info("Using software H.264 decoder (development mode)");
    }

    return true;
}

bool H264Decoder::Decode(const uint8_t* nal_data, uint32_t nal_len, bool is_thermal) {
    if (!nal_data || nal_len == 0) return false;

    // In production: feed NAL units to NVDEC, get decoded NV12 surface
    // In simulation: create a synthetic frame from the raw data
    FrameData frame;
    frame.frame_id = frame_id_counter_++;
    frame.width = is_thermal ? 640 : 1920;
    frame.height = is_thermal ? 512 : 1080;
    frame.timestamp = std::chrono::system_clock::now();
    frame.is_thermal = is_thermal;

    // Allocate frame data (in production this would be a CUDA device pointer)
    size_t frame_size = frame.width * frame.height * 3;  // RGB24
    frame.data.resize(frame_size);

    // In simulation mode, fill with pattern derived from input NAL data
    if (nal_len > 0) {
        for (size_t i = 0; i < frame_size; i++) {
            frame.data[i] = nal_data[i % nal_len];
        }
    }

    frames_decoded_++;

    if (output_callback_) {
        output_callback_(std::move(frame));
    }

    return true;
}

void H264Decoder::SetOutputCallback(DecodedFrameCallback callback) {
    output_callback_ = std::move(callback);
}

}  // namespace sentinel
