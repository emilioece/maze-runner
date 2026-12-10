// GY-521 MPU-6050 bring-up: gyro bias + yaw integrate (Z axis).
//
// Wiring: VCC 3V3, GND, SDA D14, SCL D15, AD0→GND (addr 0x68).
// ToF XSHUT F/L/R/B on D10/D11/D12/D3 driven LOW so sensors stay off I2C.
//
// Serial 115200:
//   c = recalibrate bias (hold robot still ~1.5 s)
//   z = zero yaw to 0
//   t = re-init IMU
//
// Pass criterion: after bias cal, hand-rotate ~90° → yaw ≈ 90 ± 5°.

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <avr/dtostrf.h>

static const uint8_t MPU_ADDR = 0x68;
static const uint8_t REG_SMPLRT_DIV = 0x19;
static const uint8_t REG_CONFIG = 0x1A;
static const uint8_t REG_GYRO_CONFIG = 0x1B;
static const uint8_t REG_ACCEL_CONFIG = 0x1C;
static const uint8_t REG_GYRO_ZOUT_H = 0x47;
static const uint8_t REG_PWR_MGMT_1 = 0x6B;
static const uint8_t REG_WHO_AM_I = 0x75;
static const uint8_t WHO_AM_I_EXPECT = 0x68;

// ±250 dps → 131 LSB per deg/s
static const float GYRO_LSB_PER_DPS = 131.0f;

// Flip if mounted upside-down / yaw increases the wrong way when turning left.
static const float YAW_SIGN = 1.0f;

// Hold VL53L0X in reset so they do not sit on 0x29 during IMU bring-up.
static const uint8_t PIN_TOF_XSHUT[] = {D10, D11, D12, D3};

static bool imu_ready = false;
static float bias_z_dps = 0.0f;
static float yaw_deg = 0.0f;
static uint32_t last_us = 0;

static void report(const char *name, bool ok, const char *detail)
{
    Serial.print(ok ? "[PASS] " : "[FAIL] ");
    Serial.print(name);
    Serial.print("  ");
    Serial.println(detail);
}

// STM32 Arduino nano printf often has no %f — print decimals via dtostrf.
static void print_float(float v, int width, int prec)
{
    char buf[24];
    dtostrf((double)v, width, prec, buf);
    Serial.print(buf);
}

static void hold_tof_xshut_low()
{
    for (uint8_t i = 0; i < sizeof(PIN_TOF_XSHUT) / sizeof(PIN_TOF_XSHUT[0]); i++) {
        pinMode(PIN_TOF_XSHUT[i], OUTPUT);
        digitalWrite(PIN_TOF_XSHUT[i], LOW);
    }
}

static bool mpu_write(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

static bool mpu_read(uint8_t reg, uint8_t *buf, uint8_t len)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MPU_ADDR, len) != len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
    return true;
}

static bool mpu_read_gyro_z_raw(int16_t *gz)
{
    uint8_t b[2];
    if (!mpu_read(REG_GYRO_ZOUT_H, b, 2)) return false;
    *gz = (int16_t)((b[0] << 8) | b[1]);
    return true;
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

static bool calibrate_bias(uint16_t samples, uint16_t delay_ms)
{
    Serial.println("Bias cal: keep robot STILL…");
    int64_t sum = 0;
    uint16_t ok_n = 0;
    for (uint16_t i = 0; i < samples; i++) {
        int16_t gz = 0;
        if (mpu_read_gyro_z_raw(&gz)) {
            sum += gz;
            ok_n++;
        }
        delay(delay_ms);
    }
    if (ok_n < samples / 2) {
        report("bias", false, "too many read fails");
        return false;
    }
    bias_z_dps = (sum / (float)ok_n) / GYRO_LSB_PER_DPS;
    Serial.print("[PASS] bias  n=");
    Serial.print(ok_n);
    Serial.print("  bias_z=");
    print_float(bias_z_dps, 0, 3);
    Serial.println(" dps");
    return true;
}

static bool init_imu()
{
    imu_ready = false;
    yaw_deg = 0.0f;
    bias_z_dps = 0.0f;

    Serial.println();
    Serial.println("=== GY-521 MPU-6050 yaw bring-up ===");

    char devices[80];
    scan_bus(devices, sizeof devices);
    Serial.print("I2C scan: ");
    Serial.println(devices);

    if (!device_present(MPU_ADDR)) {
        report("present", false, "no ACK at 0x68 (check VCC/GND/SDA/SCL/AD0)");
        Serial.println("RESULT: FAIL");
        return false;
    }
    report("present", true, "ACK 0x68");

    uint8_t who = 0;
    if (!mpu_read(REG_WHO_AM_I, &who, 1) || who != WHO_AM_I_EXPECT) {
        char detail[48];
        snprintf(detail, sizeof detail, "WHO_AM_I=0x%02X want 0x%02X", who, WHO_AM_I_EXPECT);
        report("whoami", false, detail);
        Serial.println("RESULT: FAIL");
        return false;
    }
    report("whoami", true, "0x68");

    // Wake, DLPF ~44 Hz, sample div → ~100 Hz, gyro ±250 dps, accel unused.
    if (!mpu_write(REG_PWR_MGMT_1, 0x00)) {
        report("wake", false, "PWR_MGMT_1 write failed");
        Serial.println("RESULT: FAIL");
        return false;
    }
    delay(50);
    mpu_write(REG_CONFIG, 0x03);
    mpu_write(REG_SMPLRT_DIV, 9);      // 1 kHz / (1+9) ≈ 100 Hz
    mpu_write(REG_GYRO_CONFIG, 0x00);  // ±250 dps
    mpu_write(REG_ACCEL_CONFIG, 0x00);
    report("config", true, "gyro ±250 dps, DLPF on");

    if (!calibrate_bias(150, 10)) {
        Serial.println("RESULT: FAIL");
        return false;
    }

    yaw_deg = 0.0f;
    last_us = micros();
    imu_ready = true;
    Serial.println("RESULT: PASS");
    Serial.println("Streaming yaw_deg. Hand-turn ~90°, expect ~90 ± 5.");
    Serial.println("Keys: c=bias  z=zero yaw  t=reinit");
    return true;
}

void setup()
{
    Serial.begin(115200);
    hold_tof_xshut_low();
    Wire.begin();
    Wire.setClock(100000);
    delay(500);
    init_imu();
}

void loop()
{
    if (Serial.available()) {
        char c = (char)Serial.read();
        if (c == 't' || c == 'T') {
            init_imu();
            return;
        }
        if (c == 'c' || c == 'C') {
            if (!imu_ready) {
                Serial.println("IMU not ready; send t");
                return;
            }
            calibrate_bias(150, 10);
            yaw_deg = 0.0f;
            last_us = micros();
            return;
        }
        if (c == 'z' || c == 'Z') {
            yaw_deg = 0.0f;
            last_us = micros();
            Serial.println("yaw zeroed");
            return;
        }
    }

    if (!imu_ready) return;

    int16_t gz_raw = 0;
    if (!mpu_read_gyro_z_raw(&gz_raw)) {
        Serial.println("gyro read FAIL");
        delay(50);
        return;
    }

    uint32_t now = micros();
    float dt_s = (now - last_us) * 1e-6f;
    last_us = now;
    if (dt_s <= 0.0f || dt_s > 0.25f) dt_s = 0.01f;  // startup / stall guard

    float gz_dps = (gz_raw / GYRO_LSB_PER_DPS) - bias_z_dps;
    yaw_deg += YAW_SIGN * gz_dps * dt_s;

    // Wrap to [-180, 180] for readability during multi-turn demos.
    while (yaw_deg > 180.0f) yaw_deg -= 360.0f;
    while (yaw_deg < -180.0f) yaw_deg += 360.0f;

    static uint32_t last_print_ms = 0;
    uint32_t ms = millis();
    if (ms - last_print_ms >= 100) {
        last_print_ms = ms;
        Serial.print("yaw_deg ");
        print_float(yaw_deg, 7, 2);
        Serial.print("  gz_dps ");
        print_float(gz_dps, 7, 2);
        Serial.print("  bias ");
        print_float(bias_z_dps, 6, 3);
        Serial.print("  dt_ms ");
        print_float(dt_s * 1000.0f, 5, 1);
        Serial.println();
    }
}
