#pragma once

bool chassisImuBegin();
bool chassisImuCalibrateBias();
void chassisImuZeroYaw();
float chassisImuYawDeg();
bool chassisImuTurnDeg(int deltaDeg, float tolDeg);
bool chassisImuReady();
