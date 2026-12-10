#pragma once

#include "maze_config.h"
#include "maze_search.h"

namespace maze {

// Classify one ToF range against that sensor's 7 cm body-gap setpoint.
inline Edge edgeFromRangeMm(int mm, int setpointMm)
{
    if (mm <= 0 || mm >= 8000) {
        return Edge::Unknown;
    }
    if (mm <= setpointMm + config::kWallSlackMm) {
        return Edge::Wall;
    }
    if (mm >= setpointMm + config::kOpenSlackMm) {
        return Edge::Open;
    }
    return Edge::Unknown;
}

inline Walls wallsFromTofMm(int frontMm, int leftMm, int rightMm)
{
    return {
        edgeFromRangeMm(frontMm, config::kSetpointFrontMm),
        edgeFromRangeMm(leftMm, config::kSetpointLeftMm),
        edgeFromRangeMm(rightMm, config::kSetpointRightMm),
    };
}

}  // namespace maze
