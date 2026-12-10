#include "API.h"

#include "../navigation/maze_config.h"
#include "../navigation/maze_search.h"
#include "../navigation/simulator_robot.h"

#include <iostream>

int main()
{
    const int width = API::mazeWidth();
    const int height = API::mazeHeight();

    maze::Cell goal{maze::config::kDefaultGoalX, maze::config::kDefaultGoalY};
    if (goal.x >= width || goal.y >= height) {
        goal = {width - 1, height - 1};
    }
    API::setText(goal.x, goal.y, "GOAL");

    maze::SimulatorRobot robot(
        API::wallFront, API::wallLeft, API::wallRight, API::turnLeft, API::turnRight,
        [](int distance) { API::moveForward(distance); },
        [](int x, int y, char c) { API::setColor(x, y, c); });

    switch (maze::search(robot, width, height, goal)) {
    case maze::Result::ReachedGoal:
        std::cerr << "Goal reached at (" << robot.x() << ", " << robot.y() << ")\n";
        return 0;
    case maze::Result::Unreachable:
        std::cerr << "Goal out of bounds or unreachable\n";
        break;
    case maze::Result::NeedObservation:
        std::cerr << "Stopped for an uncertain sensor reading\n";
        break;
    case maze::Result::MotionFailed:
        std::cerr << "Stopped after a blocked or incomplete move\n";
        break;
    }
    return 1;
}
