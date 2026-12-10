#pragma once

// Shared maze + chassis sensing config.
// ToF setpoints from chassis-face cal (marks 5/10/15 cm), target wall gap =
// wheel protrusion 3 cm + clearance 4 cm = 7 cm from body.
// Logged setpoints @7 cm: F 137 / B 115 / L 125 / R 149 mm (2026-12-09).

namespace maze {
namespace config {

constexpr int kWheelOutCm = 3;
constexpr int kClearanceCm = 4;
constexpr int kWallGapFromBodyCm = kWheelOutCm + kClearanceCm;  // 7

// Per-sensor reading expected when a side/front wall sits at the body gap.
constexpr int kSetpointFrontMm = 137;
constexpr int kSetpointBackMm = 115;
constexpr int kSetpointLeftMm = 125;
constexpr int kSetpointRightMm = 149;

// Open if clearly farther than setpoint + slack; Wall if clearly closer.
// Between → Unknown (do not treat as a free cell opening).
constexpr int kWallSlackMm = 25;
constexpr int kOpenSlackMm = 40;

// Default search grid (override from simulator API when available).
constexpr int kDefaultWidth = 8;
constexpr int kDefaultHeight = 6;
constexpr int kDefaultGoalX = 7;
constexpr int kDefaultGoalY = 5;

// Gyro: left turn increases yaw on the flat-mounted GY-521 bring-up.
constexpr float kYawSign = 1.0f;
constexpr float kTurnTolDeg = 5.0f;

// Drive polarity from chassis motor PASS.
constexpr bool kLeftInvert = false;
constexpr bool kRightInvert = false;

}  // namespace config
}  // namespace maze
