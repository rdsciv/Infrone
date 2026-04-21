#pragma once

#include "core/types.h"
#include <vector>

namespace sentinel {

class WaypointManager {
public:
    bool Initialize();

    bool PauseMission();
    bool ResumeMission();
    bool IsMissionPaused() const { return paused_; }

    int GetCurrentWaypointIndex() const;
    GpsCoord GetResumePosition() const { return resume_position_; }

private:
    bool paused_ = false;
    int pause_waypoint_index_ = -1;
    GpsCoord resume_position_{};
    bool initialized_ = false;
};

}  // namespace sentinel
