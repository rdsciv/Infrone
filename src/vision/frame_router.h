#pragma once

#include "vision/frame_buffer.h"
#include "vision/h264_decoder.h"
#include <atomic>
#include <thread>

namespace sentinel {

class FrameRouter {
public:
    bool Initialize();
    void Start();
    void Stop();

    FrameBuffer<8>& ThermalBuffer() { return thermal_buffer_; }
    FrameBuffer<8>& RgbBuffer() { return rgb_buffer_; }

    // Called by liveview manager when raw NAL data arrives
    void OnRawFrame(const uint8_t* data, uint32_t len, bool is_thermal);

private:
    void DecoderThread();

    H264Decoder thermal_decoder_;
    H264Decoder rgb_decoder_;
    FrameBuffer<8> thermal_buffer_;
    FrameBuffer<8> rgb_buffer_;

    std::thread decoder_thread_;
    std::atomic<bool> running_{false};
};

}  // namespace sentinel
