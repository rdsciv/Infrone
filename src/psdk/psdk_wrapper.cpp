#include "psdk/psdk_wrapper.h"
#include <spdlog/spdlog.h>

#ifdef GRID_SENTINEL_MOCK_PSDK
#include "simulation/mock_psdk.h"
#else
extern "C" {
#include <dji_core.h>
#include <dji_aircraft_info.h>
}
#endif

namespace sentinel {

bool PsdkWrapper::Initialize(const AppConfig& config) {
    spdlog::info("PSDK wrapper initializing...");

#ifdef GRID_SENTINEL_MOCK_PSDK
    spdlog::info("Running with mock PSDK");
#else
    T_DjiAircraftInfoBaseInfo info;
    T_DjiReturnCode ret = DjiAircraftInfo_GetBaseInfo(&info);
    if (ret == DJI_ERROR_SYSTEM_MODULE_CODE_SUCCESS) {
        spdlog::info("Connected to aircraft: type={}", info.aircraftType);
    }
#endif

    initialized_ = true;
    return true;
}

void PsdkWrapper::Shutdown() {
    if (!initialized_) return;
    spdlog::info("PSDK wrapper shutting down");
    initialized_ = false;
}

std::string PsdkWrapper::GetAircraftSerialNumber() const {
#ifdef GRID_SENTINEL_MOCK_PSDK
    return "MOCK-SN-001";
#else
    return "";
#endif
}

}  // namespace sentinel
