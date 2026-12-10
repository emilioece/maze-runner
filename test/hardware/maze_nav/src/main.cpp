// Live maze integration: ToF walls + gyro turns + motor cell steps + maze::search.
//
// Serial 115200:
//   t  status / help
//   i  init ToF + IMU (+ motors pins)
//   w  print one F/L/R wall classification
//   c  recalibrate gyro bias (stay still)
//   z  zero yaw
//   d  dry DFS on open virtual grid (no motion)
//   r  LIVE maze::search with PhysicalRobot (CLEAR WHEELS / maze first)

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include "chassis_imu.h"
#include "chassis_motors.h"
#include "chassis_tof.h"
#include "maze_config.h"
#include "maze_search.h"
#include "physical_robot.h"
#include "walls_from_tof.h"

namespace {

struct LiveSensors {
    int frontMm() const { return chassisTofMm(TOF_F); }
    int leftMm() const { return chassisTofMm(TOF_L); }
    int rightMm() const { return chassisTofMm(TOF_R); }
};

struct LiveMotion {
    bool turnDeg(int deltaDeg, float tol)
    {
        chassisMotorsStop();
        // Spin in place: left/right opposite.
        const int spin = (deltaDeg > 0) ? 35 : -35;  // +delta = left = +yaw
        chassisMotorsSet(-spin, spin);
        const bool ok = chassisImuTurnDeg(deltaDeg, tol);
        chassisMotorsStop();
        delay(80);
        return ok;
    }

    bool driveOneCell(int leftSp, int rightSp, int frontSp)
    {
        const uint32_t t0 = millis();
        while (millis() - t0 < 2500) {
            const int f = chassisTofMm(TOF_F);
            const int l = chassisTofMm(TOF_L);
            const int r = chassisTofMm(TOF_R);
            if (f <= frontSp + maze::config::kWallSlackMm) {
                chassisMotorsStop();
                return false;  // hit wall early
            }
            // Simple P toward side setpoints (wall-follow leeway).
            const int err = (l - leftSp) - (r - rightSp);
            int leftPct = 40;
            int rightPct = 40;
            if (err > 15) {
                leftPct = 32;
                rightPct = 45;
            } else if (err < -15) {
                leftPct = 45;
                rightPct = 32;
            }
            // Rough cell length ~25 cm clear corridor; timed step ~0.9 s then stop.
            chassisMotorsSet(leftPct, rightPct);
            if (millis() - t0 > 900) {
                chassisMotorsStop();
                return true;
            }
            delay(20);
        }
        chassisMotorsStop();
        return true;
    }
};

class OpenGridRobot {
public:
    maze::Walls sense()
    {
        auto edge = [&](int nx, int ny) {
            if (nx < 0 || ny < 0 || nx >= w_ || ny >= h_) return maze::Edge::Wall;
            return maze::Edge::Open;
        };
        const int h = heading_;
        constexpr int dx[] = {0, 1, 0, -1};
        constexpr int dy[] = {1, 0, -1, 0};
        return {
            edge(x_ + dx[h], y_ + dy[h]),
            edge(x_ + dx[(h + 3) % 4], y_ + dy[(h + 3) % 4]),
            edge(x_ + dx[(h + 1) % 4], y_ + dy[(h + 1) % 4]),
        };
    }
    bool face(maze::Direction d)
    {
        heading_ = static_cast<int>(d);
        return true;
    }
    bool advanceOneCell()
    {
        constexpr int dx[] = {0, 1, 0, -1};
        constexpr int dy[] = {1, 0, -1, 0};
        x_ += dx[heading_];
        y_ += dy[heading_];
        return true;
    }
    int w_ = maze::config::kDefaultWidth;
    int h_ = maze::config::kDefaultHeight;
    int x_ = 0;
    int y_ = 0;
    int heading_ = maze::North;
};

LiveSensors g_sensors;
LiveMotion g_motion;
bool hw_ok = false;

void printHelp()
{
    Serial.println("=== maze_nav integration ===");
    Serial.print("leeway body gap cm ");
    Serial.println(maze::config::kWallGapFromBodyCm);
    Serial.println("t help  i init  w walls  c bias  z yaw0  d dry  r LIVE search");
}

void printWalls()
{
    if (!chassisTofReady()) {
        Serial.println("ToF not ready — send i");
        return;
    }
    const int f = g_sensors.frontMm();
    const int l = g_sensors.leftMm();
    const int r = g_sensors.rightMm();
    const maze::Walls w = maze::wallsFromTofMm(f, l, r);
    auto name = [](maze::Edge e) {
        return e == maze::Edge::Wall ? "Wall" : e == maze::Edge::Open ? "Open" : "Unknown";
    };
    Serial.print("F ");
    Serial.print(f);
    Serial.print(" ");
    Serial.print(name(w.front));
    Serial.print("  L ");
    Serial.print(l);
    Serial.print(" ");
    Serial.print(name(w.left));
    Serial.print("  R ");
    Serial.print(r);
    Serial.print(" ");
    Serial.println(name(w.right));
}

void runDry()
{
    OpenGridRobot robot;
    const maze::Result res =
        maze::search(robot, robot.w_, robot.h_,
                     {maze::config::kDefaultGoalX, maze::config::kDefaultGoalY});
    Serial.print("dry RESULT ");
    Serial.println(static_cast<int>(res));
}

void runLive()
{
    if (!hw_ok) {
        Serial.println("init hardware first (i)");
        return;
    }
    Serial.println("LIVE search starting — ensure maze clear / wheels free");
    maze::PhysicalRobot<LiveSensors, LiveMotion> robot(g_sensors, g_motion);
    const maze::Result res = maze::search(
        robot, maze::config::kDefaultWidth, maze::config::kDefaultHeight,
        {maze::config::kDefaultGoalX, maze::config::kDefaultGoalY});
    chassisMotorsStop();
    Serial.print("live RESULT ");
    Serial.println(static_cast<int>(res));
}

bool initHw()
{
    chassisMotorsBegin();
    chassisMotorsStop();
    Wire.begin();
    Wire.setClock(100000);
    const bool tof = chassisTofBegin();
    const bool imu = chassisImuBegin();
    hw_ok = tof && imu;
    Serial.println(hw_ok ? "HW RESULT: PASS" : "HW RESULT: FAIL");
    return hw_ok;
}

}  // namespace

void setup()
{
    Serial.begin(115200);
    delay(400);
    printHelp();
}

void loop()
{
    if (!Serial.available()) return;
    const char c = static_cast<char>(Serial.read());
    switch (c) {
    case 't':
    case 'T':
        printHelp();
        break;
    case 'i':
    case 'I':
        initHw();
        break;
    case 'w':
    case 'W':
        printWalls();
        break;
    case 'c':
    case 'C':
        chassisImuCalibrateBias();
        break;
    case 'z':
    case 'Z':
        chassisImuZeroYaw();
        Serial.println("yaw zeroed");
        break;
    case 'd':
    case 'D':
        runDry();
        break;
    case 'r':
    case 'R':
        runLive();
        break;
    default:
        break;
    }
}
