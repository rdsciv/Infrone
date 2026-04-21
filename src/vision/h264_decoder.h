#pragma once

#include "core/types.h"
#include <cstdint>
#include <functional>
#include <memory>

namespace sentinel {

using DecodedFrameCallback = std::function<void(FrameData)>;

class H264Decoder {
public:
    struct Config {
        bool use_hardware = true;  // NVDEC when available, ffmpeg fallback
        uint32_t max_width = 1920;
        uint32_t max_height = 1080;
    };

    explicit H264Decoder(Config config = {});
    ~H264Decoder();

    H264Decoder(const H264Decoder&) = delete;
    H264Decoder& operator=(const H264Decoder&) = delete;

    bool Initialize();
    bool Decode(const uint8_t* nal_data, uint32_t nal_len, bool is_thermal);
    void SetOutputCallback(DecodedFrameCallback callback);

    uint64_t FramesDecoded() const { return frames_decoded_; }

private:
    Config config_;
    DecodedFrameCallback output_callback_;
    uint64_t frames_decoded_ = 0;
    uint64_t frame_id_counter_ = 0;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace sentinel
