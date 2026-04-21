#include "psdk/liveview_manager.h"
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_liveview.h>
}
#endif

namespace sentinel {

void LiveviewManager::SetFrameCallback(RawFrameCallback callback) {
    frame_callback_ = std::move(callback);
}

void LiveviewManager::ThermalStreamCallback(const uint8_t* data, uint32_t len, void* user_data) {
    auto* self = static_cast<LiveviewManager*>(user_data);
    self->thermal_frame_count_++;
    if (self->frame_callback_) {
        self->frame_callback_(data, len, true);
    }
}

void LiveviewManager::RgbStreamCallback(const uint8_t* data, uint32_t len, void* user_data) {
    auto* self = static_cast<LiveviewManager*>(user_data);
    self->rgb_frame_count_++;
    if (self->frame_callback_) {
        self->frame_callback_(data, len, false);
    }
}

bool LiveviewManager::StartStreams() {
    spdlog::info("Starting H30T dual liveview streams...");

#ifdef GRID_SENTINEL_MOCK_PSDK
    mock::SetLiveviewCallback([this](const uint8_t* data, uint32_t len) {
        ThermalStreamCallback(data, len, this);
    });
    spdlog::info("Mock liveview streams started");
#else
    // Subscribe to H30T infrared (thermal) camera stream
    T_DjiReturnCode ret = DjiLiveview_StartH264Stream(
        DJI_LIVEVIEW_CAMERA_POSITION_NO_1,
        DJI_LIVEVIEW_CAMERA_SOURCE_H20T_IR,
        reinterpret_cast<DjiLiveview_H264Callback>(ThermalStreamCallback),
        this);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Failed to start thermal liveview stream: 0x{:08X}", ret);
        return false;
    }

    // Subscribe to H30T wide/zoom (RGB) camera stream
    ret = DjiLiveview_StartH264Stream(
        DJI_LIVEVIEW_CAMERA_POSITION_NO_1,
        DJI_LIVEVIEW_CAMERA_SOURCE_H20T_WIDE,
        reinterpret_cast<DjiLiveview_H264Callback>(RgbStreamCallback),
        this);
    if (ret != DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::error("Failed to start RGB liveview stream: 0x{:08X}", ret);
        return false;
    }
#endif

    streaming_ = true;
    spdlog::info("Liveview streams active");
    return true;
}

void LiveviewManager::StopStreams() {
    if (!streaming_) return;

#ifndef GRID_SENTINEL_MOCK_PSDK
    DjiLiveview_StopH264Stream(DJI_LIVEVIEW_CAMERA_POSITION_NO_1,
                                DJI_LIVEVIEW_CAMERA_SOURCE_H20T_IR);
    DjiLiveview_StopH264Stream(DJI_LIVEVIEW_CAMERA_POSITION_NO_1,
                                DJI_LIVEVIEW_CAMERA_SOURCE_H20T_WIDE);
#endif

    streaming_ = false;
    spdlog::info("Liveview streams stopped");
}

}  // namespace sentinel
