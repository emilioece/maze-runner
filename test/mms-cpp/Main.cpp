#include "API.h"

#include <iostream>
#include <vector>

enum Direction { North, East, South, West };

constexpr int dx[] = {0, 1, 0, -1};
constexpr int dy[] = {1, 0, -1, 0};

int heading = North;
int width;
int height;
std::vector<std::vector<bool>> visited;

void face(int direction)
{
    int turnsRight = (direction - heading + 4) % 4;

    if (turnsRight == 3) {
        API::turnLeft();
    } else {
        for (int i = 0; i < turnsRight; ++i) {
            API::turnRight();
        }
    }

    heading = direction;
}

bool isGoal(int x, int y)
{
    //Old Goal that stopped in the center of the maze
    /*return x >= (width - 1) / 2 && x <= width / 2 &&
           y >= (height - 1) / 2 && y <= height / 2;*/
    return x == 7 && y == 5;

}

bool explore(int x, int y)
{
    visited[y][x] = true;
    API::setColor(x, y, 'G');
    std::cerr << "Visiting (" << x << ", " << y << ")\n";

    if (isGoal(x, y)) {
        return true;
    }

    for (int direction = North; direction <= West; ++direction) {
        int nextX = x + dx[direction];
        int nextY = y + dy[direction];

        if (nextX < 0 || nextX >= width || nextY < 0 || nextY >= height) {
            continue;
        }
        if (visited[nextY][nextX]) {
            continue;
        }

        face(direction);
        if (API::wallFront()) {
            continue;
        }

        API::moveForward();
        if (explore(nextX, nextY)) {
            return true;
        }

        std::cerr << "Backtracking to (" << x << ", " << y << ")\n";
        face((direction + 2) % 4);
        API::moveForward();
    }

    return false;
}

void testStraightCorridor()
{
    int cellsTraveled = 0;

    while (true) {
        const bool frontWall = API::wallFront();
        const bool leftWall = API::wallLeft();
        const bool rightWall = API::wallRight();

        std::cerr << "Cells traveled: " << cellsTraveled
                  << " | front: " << (frontWall ? "wall" : "open")
                  << " | left: " << (leftWall ? "wall" : "open")
                  << " | right: " << (rightWall ? "wall" : "open")
                  << '\n';

        if (frontWall) {
            std::cerr << "Stopped at the end wall\n";
            return;
        }

        API::moveForward();
        ++cellsTraveled;
    }
}

int main()
{
    width = API::mazeWidth();
    height = API::mazeHeight();
    visited.assign(height, std::vector<bool>(width, false));

    std::cerr << (explore(0, 0) ? "Goal reached\n" : "Goal unreachable\n");

    

}