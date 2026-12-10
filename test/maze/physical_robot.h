#pragma once

#include "maze_config.h"
#include "maze_search.h"
#include "walls_from_tof.h"

namespace maze {

// Nucleo-facing robot port. Bring-up sketches own the drivers; this type turns
// F/L/R millimetres (+ optional yaw) into the maze::search() contract.
//
// Pins (see docs/PINOUT.md):
//   ToF I2C D14/D15, XSHUT F/L/R/B = D10/D11/D12/D3
//   IMU AD0→GND @ 0x68 on same I2C
//   Motors L D7/D8/D9, R D4/D2/D5, inverts from maze::config
//
// sense() uses chassis-face cal setpoints + 4 cm wheel clearance leeway.
// face() / advanceOneCell() call into hooks you supply (gyro turn / drive).

template <typename Sensors, typename Motion>
class PhysicalRobot {
public:
    PhysicalRobot(Sensors& sensors, Motion& motion) : sensors_(sensors), motion_(motion) {}

    Walls sense()
    {
        const int f = sensors_.frontMm();
        const int l = sensors_.leftMm();
        const int r = sensors_.rightMm();
        return wallsFromTofMm(f, l, r);
    }

    bool face(Direction direction)
    {
        const int turnsRight = (static_cast<int>(direction) - heading_ + 4) % 4;
        int deltaDeg = 0;
        if (turnsRight == 0) {
            return true;
        }
        if (turnsRight == 1) {
            deltaDeg = -90;  // right
        } else if (turnsRight == 3) {
            deltaDeg = 90;  // left (positive yaw on chassis GY-521)
        } else {
            deltaDeg = 180;
        }
        deltaDeg = static_cast<int>(config::kYawSign * deltaDeg);
        if (!motion_.turnDeg(deltaDeg, config::kTurnTolDeg)) {
            return false;
        }
        heading_ = static_cast<int>(direction);
        return true;
    }

    bool advanceOneCell()
    {
        // Motion layer centers with L/R ToF toward setpoints, stops on front wall.
        return motion_.driveOneCell(config::kSetpointLeftMm, config::kSetpointRightMm,
                                    config::kSetpointFrontMm);
    }

    int heading() const { return heading_; }

private:
    Sensors& sensors_;
    Motion& motion_;
    int heading_ = North;
};

}  // namespace maze
