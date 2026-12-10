#pragma once

#include <array>
#include <vector>

namespace maze {

enum Direction { North = 0, East = 1, South = 2, West = 3 };
enum class Edge { Unknown, Open, Wall };
enum class Result { ReachedGoal, Unreachable, NeedObservation, MotionFailed };

struct Cell {
    int x;
    int y;
};

struct Walls {
    Edge front;
    Edge left;
    Edge right;
};

// Robot supplies sense(), face(direction), and advanceOneCell().
// Motion methods return true only after their target is reached.
// Exploration order relative to heading: left, straight, right (then backtrack).
template <typename Robot>
Result search(Robot& robot, int width, int height, Cell goal)
{
    if (width <= 0 || height <= 0 ||
        goal.x < 0 || goal.y < 0 || goal.x >= width || goal.y >= height) {
        return Result::Unreachable;
    }

    constexpr int dx[] = {0, 1, 0, -1};
    constexpr int dy[] = {1, 0, -1, 0};
    // Prefer turn-left, then straight, then right (indices relative to heading).
    constexpr int kRelPrefer[] = {3, 0, 1};

    struct Step {
        Cell cell;
        int directionToParent;
    };

    std::vector<bool> visited(static_cast<size_t>(width * height), false);
    std::vector<Step> path{{{0, 0}, -1}};
    visited[0] = true;
    int heading = North;

    while (!path.empty()) {
        const Step current = path.back();
        const Cell cell = current.cell;
        if (cell.x == goal.x && cell.y == goal.y) {
            return Result::ReachedGoal;
        }

        const Walls sensed = robot.sense();
        std::array<Edge, 4> edges{};
        edges[static_cast<size_t>(heading)] = sensed.front;
        edges[static_cast<size_t>((heading + 3) % 4)] = sensed.left;
        edges[static_cast<size_t>((heading + 1) % 4)] = sensed.right;

        bool unresolved = false;
        int nextDirection = -1;
        Cell next{};

        for (int rel : kRelPrefer) {
            const int direction = (heading + rel) % 4;
            const Cell neighbor{cell.x + dx[direction], cell.y + dy[direction]};
            if (neighbor.x < 0 || neighbor.x >= width ||
                neighbor.y < 0 || neighbor.y >= height ||
                visited[static_cast<size_t>(neighbor.y * width + neighbor.x)]) {
                continue;
            }
            const Edge e = edges[static_cast<size_t>(direction)];
            if (e == Edge::Open) {
                nextDirection = direction;
                next = neighbor;
                break;
            }
            unresolved = unresolved || (e == Edge::Unknown);
        }

        // Also note Unknown on absolute dirs we did not prefer-check for backtrack gate.
        for (int direction = North; direction <= West; ++direction) {
            const Cell neighbor{cell.x + dx[direction], cell.y + dy[direction]};
            if (neighbor.x < 0 || neighbor.x >= width ||
                neighbor.y < 0 || neighbor.y >= height ||
                visited[static_cast<size_t>(neighbor.y * width + neighbor.x)]) {
                continue;
            }
            unresolved = unresolved || (edges[static_cast<size_t>(direction)] == Edge::Unknown);
        }

        const bool backtracking = nextDirection == -1;
        if (backtracking) {
            if (unresolved) {
                return Result::NeedObservation;
            }
            if (current.directionToParent == -1) {
                return Result::Unreachable;
            }
            nextDirection = current.directionToParent;
        }

        if (!robot.face(static_cast<Direction>(nextDirection))) {
            return Result::MotionFailed;
        }
        heading = nextDirection;

        const Edge front = robot.sense().front;
        if (front == Edge::Unknown) {
            return Result::NeedObservation;
        }
        if (front == Edge::Wall || !robot.advanceOneCell()) {
            return Result::MotionFailed;
        }

        if (backtracking) {
            path.pop_back();
        } else {
            visited[static_cast<size_t>(next.y * width + next.x)] = true;
            path.push_back({next, (heading + 2) % 4});
        }
    }
    return Result::Unreachable;
}

}  // namespace maze
