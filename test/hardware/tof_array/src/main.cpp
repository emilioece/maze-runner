// Four VL53L0X bring-up (front / left / right / rear). Boot assigns unique
// I2C addresses via XSHUT, prints PASS/FAIL per check, then streams mm + scan time.
// Pass: all 4 addresses distinct and each returns a plausible first reading.
//
// Serial 115200 on the ST-Link COM port. Send 't' to rerun the checks.
//
// Wiring:
//   SDA D14, SCL D15, VIN 3V3, GND common
//   XSHUT front=D10 left=D11 right=D12 rear=D3
//   Addresses after init: F=0x30 L=0x31 R=0x32 B=0x33 (default power-up 0x29)

#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>

static const uint8_t DEFAULT_ADDR = 0x29;
static const uint8_t REG_MODEL_ID = 0xC0;
static const uint8_t MODEL_ID = 0xEE;
static const uint16_t RANGE_MAX_MM = 8190;
static const uint32_t TIMING_BUDGET_US = 33000;

enum Slot : uint8_t { SLOT_F = 0, SLOT_L, SLOT_R, SLOT_B, SLOT_COUNT };

static const char *const SLOT_NAME[SLOT_COUNT] = { "F", "L", "R", "B" };
static const uint8_t PIN_XSHUT[SLOT_COUNT] = { D10, D11, D12, D3 };
static const uint8_t SLOT_ADDR[SLOT_COUNT] = { 0x30, 0x31, 0x32, 0x33 };

static VL53L0X sensors[SLOT_COUNT];
static bool slot_ready[SLOT_COUNT];
static bool array_ready = false;

static void report(const char *name, bool ok, const char *detail)
{
    Serial.print(ok ? "[PASS] " : "[FAIL] ");
    Serial.print(name);
    Serial.print("  ");
    Serial.println(detail);
}

static bool device_present(uint8_t addr)
{
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

static int scan_bus(char *out, size_t out_len)
{
    int found = 0;
    out[0] = '\0';
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (!device_present(a)) continue;
        size_t used = strlen(out);
        snprintf(out + used, out_len - used, "%s0x%02X", found ? " " : "", a);
        found++;
    }
    if (!found) snprintf(out, out_len, "none");
    return found;
}

static void all_xshut(uint8_t level)
{
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        digitalWrite(PIN_XSHUT[i], level);
    }
}

static bool read_model_id(uint8_t addr, uint8_t *value)
{
    Wire.beginTransmission(addr);
    Wire.write(REG_MODEL_ID);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(addr, (uint8_t)1) != 1) return false;
    *value = Wire.read();
    return true;
}

static bool bring_up_slot(uint8_t i, char *detail, size_t detail_len)
{
    slot_ready[i] = false;
    digitalWrite(PIN_XSHUT[i], HIGH);
    delay(10);

    if (!device_present(DEFAULT_ADDR)) {
        snprintf(detail, detail_len, "%s no ack at 0x%02X after XSHUT high",
                 SLOT_NAME[i], DEFAULT_ADDR);
        return false;
    }

    uint8_t id = 0;
    if (!read_model_id(DEFAULT_ADDR, &id) || id != MODEL_ID) {
        snprintf(detail, detail_len, "%s model ID 0x%02X (expected 0x%02X)",
                 SLOT_NAME[i], id, MODEL_ID);
        return false;
    }

    sensors[i].setTimeout(500);
    // Pololu object defaults to 0x29; init before setAddress.
    if (!sensors[i].init()) {
        snprintf(detail, detail_len, "%s VL53L0X::init() failed", SLOT_NAME[i]);
        return false;
    }
    sensors[i].setAddress(SLOT_ADDR[i]);
    sensors[i].setMeasurementTimingBudget(TIMING_BUDGET_US);

    if (!device_present(SLOT_ADDR[i])) {
        snprintf(detail, detail_len, "%s missing after setAddress 0x%02X",
                 SLOT_NAME[i], SLOT_ADDR[i]);
        return false;
    }
    if (device_present(DEFAULT_ADDR)) {
        snprintf(detail, detail_len, "%s still answering at 0x%02X after readdress",
                 SLOT_NAME[i], DEFAULT_ADDR);
        return false;
    }

    uint16_t mm = sensors[i].readRangeSingleMillimeters();
    bool read_ok = !sensors[i].timeoutOccurred() && mm < RANGE_MAX_MM;
    if (!read_ok) {
        snprintf(detail, detail_len, "%s first read fail (%u mm, timeout=%d)",
                 SLOT_NAME[i], mm, (int)sensors[i].timeoutOccurred());
        return false;
    }

    snprintf(detail, detail_len, "%s @0x%02X first %u mm", SLOT_NAME[i], SLOT_ADDR[i], mm);
    slot_ready[i] = true;
    return true;
}

static void run_checks(void)
{
    char detail[96];
    char devices[64];
    array_ready = false;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) slot_ready[i] = false;

    Serial.println();
    Serial.println("=== VL53L0X array bring-up (F/L/R/B) ===");

    all_xshut(LOW);
    delay(10);
    scan_bus(devices, sizeof devices);
    bool bus_clear = !device_present(DEFAULT_ADDR);
    snprintf(detail, sizeof detail, "all XSHUT low, devices: %s", devices);
    report("bus clear  ", bus_clear, detail);
    if (!bus_clear) {
        Serial.println("  A sensor still answers at 0x29 with XSHUT low — check wiring.");
        Serial.println("RESULT: FAIL");
        return;
    }

    bool all_ok = true;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        char label[16];
        snprintf(label, sizeof label, "init %-6s", SLOT_NAME[i]);
        bool ok = bring_up_slot(i, detail, sizeof detail);
        report(label, ok, detail);
        if (!ok) all_ok = false;
        // Stop bringing up more sensors if one failed so the bus stays diagnosable.
        if (!ok) break;
    }

    scan_bus(devices, sizeof devices);
    bool addrs_ok = true;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        if (!slot_ready[i] || !device_present(SLOT_ADDR[i])) addrs_ok = false;
    }
    addrs_ok = addrs_ok && !device_present(DEFAULT_ADDR);
    snprintf(detail, sizeof detail, "devices: %s", devices);
    report("addresses  ", addrs_ok, detail);

    array_ready = all_ok && addrs_ok;
    Serial.println(array_ready ? "RESULT: PASS" : "RESULT: FAIL");
    if (array_ready) {
        Serial.println("Streaming: F L R B mm + full-scan us. Send 't' to rerun checks.");
        for (uint8_t i = 0; i < SLOT_COUNT; i++) {
            sensors[i].startContinuous();
        }
    }
}

void setup()
{
    Serial.begin(115200);
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        pinMode(PIN_XSHUT[i], OUTPUT);
        digitalWrite(PIN_XSHUT[i], LOW);
    }
    Wire.begin();
    Wire.setClock(400000);
    delay(500);
    run_checks();
}

void loop()
{
    if (Serial.available() && (char)Serial.read() == 't') {
        if (array_ready) {
            for (uint8_t i = 0; i < SLOT_COUNT; i++) {
                if (slot_ready[i]) sensors[i].stopContinuous();
            }
        }
        run_checks();
        return;
    }
    if (!array_ready) return;

    uint16_t mm[SLOT_COUNT];
    uint32_t t0 = micros();
    bool ok = true;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        mm[i] = sensors[i].readRangeContinuousMillimeters();
        if (sensors[i].timeoutOccurred() || mm[i] >= RANGE_MAX_MM) ok = false;
    }
    uint32_t scan_us = micros() - t0;

    if (!ok) {
        Serial.printf("timeout/oor  F %u  L %u  R %u  B %u  scan_us %lu\n",
                      mm[SLOT_F], mm[SLOT_L], mm[SLOT_R], mm[SLOT_B],
                      (unsigned long)scan_us);
        return;
    }

    Serial.printf("F %4u  L %4u  R %4u  B %4u  scan_us %6lu\n",
                  mm[SLOT_F], mm[SLOT_L], mm[SLOT_R], mm[SLOT_B],
                  (unsigned long)scan_us);
}
