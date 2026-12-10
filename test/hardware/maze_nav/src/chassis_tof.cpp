#include "chassis_tof.h"

#include <Wire.h>

static const uint8_t DEFAULT_ADDR = 0x29;
static const uint8_t PIN_XSHUT[TOF_COUNT] = {D10, D11, D12, D3};
static const uint8_t SLOT_ADDR[TOF_COUNT] = {0x30, 0x31, 0x32, 0x33};
static const uint16_t RANGE_MAX_MM = 8190;
static const uint32_t TIMING_BUDGET_US = 33000;

static VL53L0X sensors[TOF_COUNT];
static bool ready_ = false;

static bool present(uint8_t addr)
{
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

bool chassisTofBegin()
{
    ready_ = false;
    for (uint8_t i = 0; i < TOF_COUNT; i++) {
        pinMode(PIN_XSHUT[i], OUTPUT);
        digitalWrite(PIN_XSHUT[i], LOW);
    }
    delay(20);

    for (uint8_t i = 0; i < TOF_COUNT; i++) {
        digitalWrite(PIN_XSHUT[i], HIGH);
        delay(50);
        if (!present(DEFAULT_ADDR)) {
            Serial.print("[FAIL] tof bring-up missing default for slot ");
            Serial.println(i);
            return false;
        }
        sensors[i] = VL53L0X();
        sensors[i].setTimeout(500);
        if (!sensors[i].init()) {
            Serial.print("[FAIL] tof init slot ");
            Serial.println(i);
            return false;
        }
        sensors[i].setAddress(SLOT_ADDR[i]);
        sensors[i].setMeasurementTimingBudget(TIMING_BUDGET_US);
        sensors[i].startContinuous();
    }
    ready_ = true;
    Serial.println("[PASS] tof array addressed 0x30-0x33 continuous");
    return true;
}

bool chassisTofReady() { return ready_; }

int chassisTofMm(TofSlot slot)
{
    if (!ready_ || slot >= TOF_COUNT) return 8190;
    uint16_t mm = sensors[slot].readRangeContinuousMillimeters();
    if (sensors[slot].timeoutOccurred() || mm >= RANGE_MAX_MM) return 8190;
    return static_cast<int>(mm);
}
