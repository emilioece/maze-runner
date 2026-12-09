// Four VL53L0X bring-up (front / left / right / rear).
// First tests each sensor alone (others held in XSHUT), then if all pass
// assigns unique addresses and streams F/L/R/B.
//
// Serial 115200: send 't' to rerun. '1'/'2'/'3'/'4' = solo F/L/R/B again.
//
// Wiring:
//   SDA D14, SCL D15, VIN 3V3, GND common
//   XSHUT front=D10 left=D11 right=D12 rear=D3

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

// Solo test: only this XSHUT high, stay at default 0x29, then power it back down.
static bool test_slot_solo(uint8_t i, char *detail, size_t detail_len)
{
    slot_ready[i] = false;
    all_xshut(LOW);
    delay(20);

    digitalWrite(PIN_XSHUT[i], HIGH);
    delay(50);  // boot after XSHUT release

    char devices[64];
    scan_bus(devices, sizeof devices);

    if (!device_present(DEFAULT_ADDR)) {
        snprintf(detail, detail_len, "no ack at 0x29 (bus: %s) — check XSHUT/%s power",
                 devices, SLOT_NAME[i]);
        digitalWrite(PIN_XSHUT[i], LOW);
        return false;
    }

    uint8_t id = 0;
    if (!read_model_id(DEFAULT_ADDR, &id) || id != MODEL_ID) {
        snprintf(detail, detail_len, "model ID 0x%02X (want 0x%02X), bus: %s",
                 id, MODEL_ID, devices);
        digitalWrite(PIN_XSHUT[i], LOW);
        return false;
    }

    // Fresh object state for this solo attempt.
    sensors[i] = VL53L0X();
    sensors[i].setTimeout(500);
    if (!sensors[i].init()) {
        snprintf(detail, detail_len, "init() failed (seen at 0x29, bus: %s)", devices);
        digitalWrite(PIN_XSHUT[i], LOW);
        return false;
    }
    sensors[i].setMeasurementTimingBudget(TIMING_BUDGET_US);

    uint16_t mm = sensors[i].readRangeSingleMillimeters();
    bool read_ok = !sensors[i].timeoutOccurred() && mm < RANGE_MAX_MM;
    digitalWrite(PIN_XSHUT[i], LOW);
    delay(10);

    if (!read_ok) {
        snprintf(detail, detail_len, "read fail %u mm timeout=%d",
                 mm, (int)sensors[i].timeoutOccurred());
        return false;
    }

    snprintf(detail, detail_len, "solo OK  first %u mm  (bus had %s)", mm, devices);
    slot_ready[i] = true;
    return true;
}

static bool bring_up_slot_addressed(uint8_t i, char *detail, size_t detail_len)
{
    digitalWrite(PIN_XSHUT[i], HIGH);
    delay(50);

    if (!device_present(DEFAULT_ADDR)) {
        snprintf(detail, detail_len, "%s no ack at 0x29", SLOT_NAME[i]);
        return false;
    }

    sensors[i] = VL53L0X();
    sensors[i].setTimeout(500);
    if (!sensors[i].init()) {
        snprintf(detail, detail_len, "%s init() failed", SLOT_NAME[i]);
        return false;
    }
    sensors[i].setAddress(SLOT_ADDR[i]);
    sensors[i].setMeasurementTimingBudget(TIMING_BUDGET_US);

    if (!device_present(SLOT_ADDR[i])) {
        snprintf(detail, detail_len, "%s missing at 0x%02X", SLOT_NAME[i], SLOT_ADDR[i]);
        return false;
    }

    uint16_t mm = sensors[i].readRangeSingleMillimeters();
    bool read_ok = !sensors[i].timeoutOccurred() && mm < RANGE_MAX_MM;
    if (!read_ok) {
        snprintf(detail, detail_len, "%s read fail %u mm", SLOT_NAME[i], mm);
        return false;
    }

    snprintf(detail, detail_len, "%s @0x%02X %u mm", SLOT_NAME[i], SLOT_ADDR[i], mm);
    return true;
}

static void run_checks(void)
{
    char detail[96];
    char devices[64];
    array_ready = false;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) slot_ready[i] = false;

    Serial.println();
    Serial.println("=== VL53L0X individual then array ===");

    all_xshut(LOW);
    delay(20);
    scan_bus(devices, sizeof devices);
    bool bus_clear = !device_present(DEFAULT_ADDR);
    snprintf(detail, sizeof detail, "all XSHUT low, devices: %s", devices);
    report("bus clear  ", bus_clear, detail);
    if (!bus_clear) {
        Serial.println("  Something still on 0x29 — an XSHUT may be floating/high.");
        Serial.println("RESULT: FAIL");
        return;
    }

    Serial.println("--- solo tests (one XSHUT at a time) ---");
    uint8_t solo_pass = 0;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        char label[16];
        snprintf(label, sizeof label, "solo %-5s", SLOT_NAME[i]);
        bool ok = test_slot_solo(i, detail, sizeof detail);
        report(label, ok, detail);
        if (ok) solo_pass++;
    }

    Serial.printf("Solo summary: %u / %u passed\n", solo_pass, (unsigned)SLOT_COUNT);
    if (solo_pass != SLOT_COUNT) {
        Serial.println("RESULT: FAIL (fix wiring on failed slots; skip array assign)");
        Serial.println("Send t=all  1=F 2=L 3=R 4=B");
        return;
    }

    Serial.println("--- assign addresses ---");
    all_xshut(LOW);
    delay(20);
    bool all_ok = true;
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        char label[16];
        snprintf(label, sizeof label, "addr %-5s", SLOT_NAME[i]);
        bool ok = bring_up_slot_addressed(i, detail, sizeof detail);
        report(label, ok, detail);
        slot_ready[i] = ok;
        if (!ok) {
            all_ok = false;
            break;
        }
    }

    scan_bus(devices, sizeof devices);
    bool addrs_ok = all_ok;
    for (uint8_t i = 0; i < SLOT_COUNT && addrs_ok; i++) {
        if (!device_present(SLOT_ADDR[i])) addrs_ok = false;
    }
    if (device_present(DEFAULT_ADDR)) addrs_ok = false;
    snprintf(detail, sizeof detail, "devices: %s", devices);
    report("addresses  ", addrs_ok, detail);

    array_ready = all_ok && addrs_ok;
    Serial.println(array_ready ? "RESULT: PASS" : "RESULT: FAIL");
    if (array_ready) {
        Serial.println("Streaming F L R B. Send t to rerun.");
        for (uint8_t i = 0; i < SLOT_COUNT; i++) sensors[i].startContinuous();
    } else {
        Serial.println("Send t=all  1=F 2=L 3=R 4=B");
    }
}

static void run_one_solo(uint8_t i)
{
    char detail[96];
    char label[16];
    array_ready = false;
    all_xshut(LOW);
    delay(20);
    snprintf(label, sizeof label, "solo %-5s", SLOT_NAME[i]);
    bool ok = test_slot_solo(i, detail, sizeof detail);
    report(label, ok, detail);
    Serial.println(ok ? "RESULT: PASS" : "RESULT: FAIL");
}

void setup()
{
    Serial.begin(115200);
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
        pinMode(PIN_XSHUT[i], OUTPUT);
        digitalWrite(PIN_XSHUT[i], LOW);
    }
    Wire.begin();
    Wire.setClock(100000);  // safer on long breadboard wiring
    delay(500);
    run_checks();
}

void loop()
{
    if (!Serial.available()) {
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
        } else {
            Serial.printf("F %4u  L %4u  R %4u  B %4u  scan_us %6lu\n",
                          mm[SLOT_F], mm[SLOT_L], mm[SLOT_R], mm[SLOT_B],
                          (unsigned long)scan_us);
        }
        return;
    }

    char c = (char)Serial.read();
    if (array_ready) {
        for (uint8_t i = 0; i < SLOT_COUNT; i++) {
            if (slot_ready[i]) sensors[i].stopContinuous();
        }
        array_ready = false;
    }
    if (c == 't' || c == 'T') {
        run_checks();
    } else if (c == '1') {
        run_one_solo(SLOT_F);
    } else if (c == '2') {
        run_one_solo(SLOT_L);
    } else if (c == '3') {
        run_one_solo(SLOT_R);
    } else if (c == '4') {
        run_one_solo(SLOT_B);
    }
}
