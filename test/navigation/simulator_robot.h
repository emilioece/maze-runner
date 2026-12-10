#pragma once

#include "maze_search.h"

#include <functional>

namespace maze {

// Mackemaze (mms) adapter: wallFront/Left/Right + turn/move callbacks.
class SimulatorRobot {
public:
    using WallFn = std::function<bool()>;
    using VoidFn = std::function<void()>;
    using MoveFn = std::function<void(int)>;
    using ColorFn = std::function<void(int, int, char)>;

    SimulatorRobot(WallFn wallFront, WallFn wallLeft, WallFn wallRight,
                   VoidFn turnLeft, VoidFn turnRight, MoveFn moveForward,
                   ColorFn setColor = nullptr)
        : wallFront_(std::move(wallFront)),
          wallLeft_(std::move(wallLeft)),
          wallRight_(std::move(wallRight)),
          turnLeft_(std::move(turnLeft)),
          turnRight_(std::move(turnRight)),
          moveForward_(std::move(moveForward)),
          setColor_(std::move(setColor))
    {
    }

    Walls sense()
    {
        return {
            wallFront_() ? Edge::Wall : Edge::Open,
            wallLeft_() ? Edge::Wall : Edge::Open,
            wallRight_() ? Edge::Wall : Edge::Open,
        };
    }

    bool face(Direction direction)
    {
        const int turnsRight = (static_cast<int>(direction) - heading_ + 4) % 4;
        if (turnsRight == 3) {
            turnLeft_();
        } else {
            for (int turn = 0; turn < turnsRight; ++turn) {
                turnRight_();
            }
        }
        heading_ = static_cast<int>(direction);
        return true;
    }

    bool advanceOneCell()
    {
        moveForward_(1);
        x_ += dx_[heading_];
        y_ += dy_[heading_];
        if (setColor_) {
            setColor_(x_, y_, 'G');
        }
        return true;
    }

    int x() const { return x_; }
    int y() const { return y_; }
    int heading() const { return heading_; }

private:
    static constexpr int dx_[4] = {0, 1, 0, -1};
    static constexpr int dy_[4] = {1, 0, -1, 0};

    WallFn wallFront_;
    WallFn wallLeft_;
    WallFn wallRight_;
    VoidFn turnLeft_;
    VoidFn turnRight_;
    MoveFn moveForward_;
    ColorFn setColor_;
    int heading_ = North;
    int x_ = 0;
    int y_ = 0;
};

}  // namespace maze
