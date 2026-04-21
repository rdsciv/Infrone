#pragma once

#include "core/config_manager.h"
#include <string>

namespace sentinel {

class PsdkWrapper {
public:
    bool Initialize(const AppConfig& config);
    void Shutdown();
    std::string GetAircraftSerialNumber() const;

private:
    bool initialized_ = false;
};

}  // namespace sentinel
