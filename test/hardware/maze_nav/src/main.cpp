// Maze nav integration shell on Nucleo F401RE.
// Compiles shared navigation headers with chassis cal/leeway constants.
// Sensors/Motion are stubs — replace with VL53L0X + MPU-6050 + L298N drivers
// from test/hardware/{tof_array,imu,motors} for a live run.
//
// Serial: g = run dry DFS on an open virtual grid (no motors), s = stop note.

#include <Arduino.h>

#include "maze_config.h"
#include "maze_search.h"
#include "physical_robot.h"
#include "walls_from_tof.h"

namespace {

struct StubSensors {
    int frontMm() const { return front_; }
    int leftMm() const { return left_; }
    int rightMm() const { return right_; }
    int front_ = 400;
    int left_ = 400;
    int right_ = 400;
};

struct StubMotion {
    bool turnDeg(int deltaDeg, float /*tol*/)
    {
        Serial.print("stub turnDeg ");
        Serial.println(deltaDeg);
        return true;
    }
    bool driveOneCell(int /*leftSp*/, int /*rightSp*/, int /*frontSp*/)
    {
        Serial.println("stub driveOneCell");
        return true;
    }
};

// Open-grid fake for on-device dry run of maze::search (no hardware motion).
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

    bool face(maze::Direction direction)
    {
        heading_ = static_cast<int>(direction);
        return true;
    }

    bool advanceOneCell()
    {
        constexpr int dx[] = {0, 1, 0, -1};
        constexpr int dy[] = {1, 0, -1, 0};
        x_ += dx[heading_];
        y_ += dy[heading_];
        Serial.print("cell ");
        Serial.print(x_);
        Serial.print(",");
        Serial.println(y_);
        return true;
    }

    int w_ = maze::config::kDefaultWidth;
    int h_ = maze::config::kDefaultHeight;
    int x_ = 0;
    int y_ = 0;
    int heading_ = maze::North;
};

StubSensors g_sensors;
StubMotion g_motion;

void printConfig()
{
    Serial.println("=== maze_nav (stub) ===");
    Serial.print("wall gap body cm ");
    Serial.println(maze::config::kWallGapFromBodyCm);
    Serial.print("setpoints F/L/R/B mm ");
    Serial.print(maze::config::kSetpointFrontMm);
    Serial.print("/");
    Serial.print(maze::config::kSetpointLeftMm);
    Serial.print("/");
    Serial.print(maze::config::kSetpointRightMm);
    Serial.print("/");
    Serial.println(maze::config::kSetpointBackMm);
    Serial.print("demo wallsFromTof @400mm front -> ");
    const maze::Edge e = maze::edgeFromRangeMm(400, maze::config::kSetpointFrontMm);
    Serial.println(e == maze::Edge::Open ? "Open" : e == maze::Edge::Wall ? "Wall" : "Unknown");
    Serial.println("Keys: g=dry search  t=print config");
}

void runDrySearch()
{
    OpenGridRobot robot;
    const maze::Cell goal{maze::config::kDefaultGoalX, maze::config::kDefaultGoalY};
    const maze::Result r = maze::search(robot, robot.w_, robot.h_, goal);
    Serial.print("RESULT ");
    switch (r) {
    case maze::Result::ReachedGoal: Serial.println("ReachedGoal"); break;
    case maze::Result::Unreachable: Serial.println("Unreachable"); break;
    case maze::Result::NeedObservation: Serial.println("NeedObservation"); break;
    case maze::Result::MotionFailed: Serial.println("MotionFailed"); break;
    }
}

}  // namespace

void setup()
{
    Serial.begin(115200);
    delay(400);
    printConfig();

    // Touch PhysicalRobot template so it stays compiled for the next driver drop-in.
    maze::PhysicalRobot<StubSensors, StubMotion> physical(g_sensors, g_motion);
    (void)physical.sense();
}

void loop()
{
    if (!Serial.available()) return;
    const char c = static_cast<char>(Serial.read());
    if (c == 'g' || c == 'G') {
        runDrySearch();
    } else if (c == 't' || c == 'T') {
        printConfig();
    }
}
