#include "chassis_imu.h"

#include <Arduino.h>
#include <Wire.h>
#include <avr/dtostrf.h>

#include "maze_config.h"

static const uint8_t MPU_ADDR = 0x68;
static const uint8_t REG_SMPLRT_DIV = 0x19;
static const uint8_t REG_CONFIG = 0x1A;
static const uint8_t REG_GYRO_CONFIG = 0x1B;
static const uint8_t REG_GYRO_ZOUT_H = 0x47;
static const uint8_t REG_PWR_MGMT_1 = 0x6B;
static const uint8_t REG_WHO_AM_I = 0x75;
static const float GYRO_LSB_PER_DPS = 131.0f;

static bool ready_ = false;
static float bias_z_dps_ = 0.0f;
static float yaw_deg_ = 0.0f;
static uint32_t last_us_ = 0;

static bool mpuWrite(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

static bool mpuRead(uint8_t reg, uint8_t *buf, uint8_t len)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MPU_ADDR, len) != len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
    return true;
}

static bool readGzRaw(int16_t *gz)
{
    uint8_t b[2];
    if (!mpuRead(REG_GYRO_ZOUT_H, b, 2)) return false;
    *gz = (int16_t)((b[0] << 8) | b[1]);
    return true;
}

static void integrateOnce()
{
    int16_t raw = 0;
    if (!readGzRaw(&raw)) return;
    uint32_t now = micros();
    float dt = (now - last_us_) * 1e-6f;
    last_us_ = now;
    if (dt <= 0.0f || dt > 0.25f) dt = 0.01f;
    float gz = (raw / GYRO_LSB_PER_DPS) - bias_z_dps_;
    yaw_deg_ += maze::config::kYawSign * gz * dt;
    while (yaw_deg_ > 180.0f) yaw_deg_ -= 360.0f;
    while (yaw_deg_ < -180.0f) yaw_deg_ += 360.0f;
}

bool chassisImuBegin()
{
    ready_ = false;
    Wire.beginTransmission(MPU_ADDR);
    if (Wire.endTransmission() != 0) {
        Serial.println("[FAIL] imu no ACK 0x68");
        return false;
    }
    uint8_t who = 0;
    if (!mpuRead(REG_WHO_AM_I, &who, 1) || who != 0x68) {
        Serial.println("[FAIL] imu WHO_AM_I");
        return false;
    }
    mpuWrite(REG_PWR_MGMT_1, 0x00);
    delay(50);
    mpuWrite(REG_CONFIG, 0x03);
    mpuWrite(REG_SMPLRT_DIV, 9);
    mpuWrite(REG_GYRO_CONFIG, 0x00);
    if (!chassisImuCalibrateBias()) return false;
    yaw_deg_ = 0.0f;
    last_us_ = micros();
    ready_ = true;
    Serial.println("[PASS] imu ready");
    return true;
}

bool chassisImuCalibrateBias()
{
    Serial.println("IMU bias: keep still…");
    int64_t sum = 0;
    uint16_t ok = 0;
    for (uint16_t i = 0; i < 150; i++) {
        int16_t raw = 0;
        if (readGzRaw(&raw)) {
            sum += raw;
            ok++;
        }
        delay(10);
    }
    if (ok < 75) {
        Serial.println("[FAIL] imu bias");
        return false;
    }
    bias_z_dps_ = (sum / (float)ok) / GYRO_LSB_PER_DPS;
    char buf[16];
    dtostrf(bias_z_dps_, 0, 3, buf);
    Serial.print("[PASS] imu bias_z=");
    Serial.print(buf);
    Serial.println(" dps");
    return true;
}

void chassisImuZeroYaw()
{
    yaw_deg_ = 0.0f;
    last_us_ = micros();
}

float chassisImuYawDeg()
{
    if (ready_) integrateOnce();
    return yaw_deg_;
}

bool chassisImuReady() { return ready_; }

bool chassisImuTurnDeg(int deltaDeg, float tolDeg)
{
    if (!ready_) return false;
    chassisImuZeroYaw();
    const float target = static_cast<float>(deltaDeg);
    const uint32_t t0 = millis();
    while (millis() - t0 < 4000) {
        integrateOnce();
        if (fabsf(yaw_deg_ - target) <= tolDeg) {
            return true;
        }
        delay(5);
    }
    Serial.print("[FAIL] turn timeout yaw=");
    char buf[16];
    dtostrf(yaw_deg_, 0, 2, buf);
    Serial.println(buf);
    return false;
}
