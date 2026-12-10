#include "API.h"
#include "../../navigation/maze_search.h"

#include <iostream>

class SimulatorRobot {
public:
    maze::Walls sense()
    {
        return {edge(API::wallFront()), edge(API::wallLeft()), edge(API::wallRight())};
    }

    bool face(maze::Direction direction)
    {
        const int turnsRight = (direction - heading + 4) % 4;
        if (turnsRight == 3) {
            API::turnLeft();
        } else {
            for (int turn = 0; turn < turnsRight; ++turn) {
                API::turnRight();
            }
        }
        heading = direction;
        return true;
    }

    bool advanceOneCell()
    {
        API::moveForward();
        x += dx[heading];
        y += dy[heading];
        API::setColor(x, y, 'G');
        std::cerr << "Arrived at (" << x << ", " << y << ")\n";
        return true;
    }

private:
    static maze::Edge edge(bool wall)
    {
        return wall ? maze::Edge::Wall : maze::Edge::Open;
    }

    static constexpr int dx[] = {0, 1, 0, -1};
    static constexpr int dy[] = {1, 0, -1, 0};
    maze::Direction heading = maze::North;
    int x = 0;
    int y = 0;
};

int main()
{
    SimulatorRobot robot;
    constexpr maze::Cell goal{7, 5};
    const int width = API::mazeWidth();
    const int height = API::mazeHeight();

    if (goal.x < width && goal.y < height) {
        API::setText(goal.x, goal.y, "GOAL");
    }

    switch (maze::search(robot, width, height, goal)) {
    case maze::Result::ReachedGoal:
        std::cerr << "Goal reached\n";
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