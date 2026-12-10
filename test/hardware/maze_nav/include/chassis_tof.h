#pragma once

#include <Arduino.h>
#include <VL53L0X.h>

// F/L/R used for maze walls; B brought up for bus health / future.
enum TofSlot : uint8_t { TOF_F = 0, TOF_L, TOF_R, TOF_B, TOF_COUNT };

bool chassisTofBegin();
int chassisTofMm(TofSlot slot);
bool chassisTofReady();
