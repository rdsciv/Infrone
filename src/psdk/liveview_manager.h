#pragma once

#include "core/types.h"
#include <atomic>
#include <functional>
#include <cstdint>

namespace sentinel {

using RawFrameCallback = std::function<void(const uint8_t* data, uint32_t len, bool is_thermal)>;

class LiveviewManager {
public:
    bool StartStreams();
    void StopStreams();
    void SetFrameCallback(RawFrameCallback callback);

    uint64_t ThermalFrameCount() const { return thermal_frame_count_.load(); }
    uint64_t RgbFrameCount() const { return rgb_frame_count_.load(); }

private:
    static void ThermalStreamCallback(const uint8_t* data, uint32_t len, void* user_data);
    static void RgbStreamCallback(const uint8_t* data, uint32_t len, void* user_data);

    RawFrameCallback frame_callback_;
    std::atomic<uint64_t> thermal_frame_count_{0};
    std::atomic<uint64_t> rgb_frame_count_{0};
    bool streaming_ = false;
};

}  // namespace sentinel
