#pragma once

#include <Arduino.h>

void chassisMotorsBegin();
void chassisMotorsStop();
// pct -100..100 per side (applies maze::config inverts in .cpp).
void chassisMotorsSet(int leftPct, int rightPct);
