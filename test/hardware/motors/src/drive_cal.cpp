// Mount calibration: blue USER button starts forward, then reverse, then stop.
// Use this with wheels ON the floor to see if the chassis tracks straight.
//
// Power (battery-only):
//   Pack +  -> L298N VS  AND  Nucleo VIN (7-12 V OK; your ~9.8 V is fine)
//   Pack -  -> L298N GND AND Nucleo GND  (YES — common ground is required)
//   Nucleo JP5 jumper on E5V (not U5V) when running without USB
//   Do NOT put pack voltage on the Nucleo 5V or 3V3 pins
//
// Motors: L D7/D8/D9, R D4/D2/D5, ENA/ENB jumpers off.
// Blue button = USER_BTN (PC13), active low. Press once to run; hold to abort.

#include <Arduino.h>

static const uint8_t PIN_LEFT_IN1  = D7;
static const uint8_t PIN_LEFT_IN2  = D8;
static const uint8_t PIN_LEFT_PWM  = D9;
static const uint8_t PIN_RIGHT_IN3 = D4;
static const uint8_t PIN_RIGHT_IN4 = D2;
static const uint8_t PIN_RIGHT_PWM = D5;

static const bool LEFT_INVERT = false;
static const bool RIGHT_INVERT = false;

static const uint32_t LEG_MS = 2500;   // forward and reverse duration
static const uint32_t PAUSE_MS = 400;  // coast between legs
static const int DRIVE_PCT = 60;      // both wheels same command

static void motor_stop(void)
{
    digitalWrite(PIN_LEFT_IN1, LOW);
    digitalWrite(PIN_LEFT_IN2, LOW);
    digitalWrite(PIN_RIGHT_IN3, LOW);
    digitalWrite(PIN_RIGHT_IN4, LOW);
    digitalWrite(PIN_LEFT_PWM, LOW);
    digitalWrite(PIN_RIGHT_PWM, LOW);
}

static void motor_set(int left_pct, int right_pct)
{
    left_pct = constrain(left_pct, -100, 100);
    right_pct = constrain(right_pct, -100, 100);
    if (LEFT_INVERT) left_pct = -left_pct;
    if (RIGHT_INVERT) right_pct = -right_pct;

    if (left_pct > 0) {
        digitalWrite(PIN_LEFT_IN1, HIGH);
        digitalWrite(PIN_LEFT_IN2, LOW);
    } else if (left_pct < 0) {
        digitalWrite(PIN_LEFT_IN1, LOW);
        digitalWrite(PIN_LEFT_IN2, HIGH);
    } else {
        digitalWrite(PIN_LEFT_IN1, LOW);
        digitalWrite(PIN_LEFT_IN2, LOW);
    }

    if (right_pct > 0) {
        digitalWrite(PIN_RIGHT_IN3, HIGH);
        digitalWrite(PIN_RIGHT_IN4, LOW);
    } else if (right_pct < 0) {
        digitalWrite(PIN_RIGHT_IN3, LOW);
        digitalWrite(PIN_RIGHT_IN4, HIGH);
    } else {
        digitalWrite(PIN_RIGHT_IN3, LOW);
        digitalWrite(PIN_RIGHT_IN4, LOW);
    }

    digitalWrite(PIN_LEFT_PWM, left_pct != 0 ? HIGH : LOW);
    digitalWrite(PIN_RIGHT_PWM, right_pct != 0 ? HIGH : LOW);
}

static bool button_down(void)
{
    return digitalRead(USER_BTN) == LOW;  // Nucleo blue button, active low
}

static void wait_button_press(void)
{
    // Wait for release first so a held boot press does not auto-start.
    while (button_down()) delay(10);
    delay(30);
    while (!button_down()) {
        digitalWrite(LED_BUILTIN, (millis() / 400) & 1);
        delay(10);
    }
    delay(40);  // debounce
    while (button_down()) delay(10);
    digitalWrite(LED_BUILTIN, LOW);
}

// Returns false if user holds the button to abort.
static bool hold_ms(uint32_t ms)
{
    uint32_t start = millis();
    while (millis() - start < ms) {
        if (button_down()) {
            motor_stop();
            return false;
        }
        delay(10);
    }
    return true;
}

static void run_out_and_back(void)
{
    Serial.println("RUN: forward");
    digitalWrite(LED_BUILTIN, HIGH);
    motor_set(DRIVE_PCT, DRIVE_PCT);
    if (!hold_ms(LEG_MS)) {
        Serial.println("ABORT");
        return;
    }

    motor_stop();
    if (!hold_ms(PAUSE_MS)) {
        Serial.println("ABORT");
        return;
    }

    Serial.println("RUN: reverse");
    motor_set(-DRIVE_PCT, -DRIVE_PCT);
    if (!hold_ms(LEG_MS)) {
        Serial.println("ABORT");
        return;
    }

    motor_stop();
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("DONE — press USER again");
}

void setup()
{
    Serial.begin(115200);
    pinMode(PIN_LEFT_IN1, OUTPUT);
    pinMode(PIN_LEFT_IN2, OUTPUT);
    pinMode(PIN_LEFT_PWM, OUTPUT);
    pinMode(PIN_RIGHT_IN3, OUTPUT);
    pinMode(PIN_RIGHT_IN4, OUTPUT);
    pinMode(PIN_RIGHT_PWM, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(USER_BTN, INPUT_PULLUP);
    motor_stop();
    delay(300);
    Serial.println();
    Serial.println("=== drive_cal: USER button = out then back ===");
    Serial.println("Hold USER during motion to abort. Wheels on floor OK.");
}

void loop()
{
    wait_button_press();
    run_out_and_back();
}
