#pragma once

#include <string>

namespace sentinel {

enum class ThermalPalette : uint8_t {
    kWhiteHot = 0,
    kBlackHot,
    kRedHot,
    kRainbow,
    kIronbow,
};

class CameraManager {
public:
    bool Initialize();
    bool SetThermalPalette(ThermalPalette palette);
    bool SetIsothermRange(float min_celsius, float max_celsius);
    bool CapturePhoto(const std::string& save_path);

private:
    bool initialized_ = false;
};

}  // namespace sentinel
