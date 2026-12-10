#include "chassis_motors.h"

#include "maze_config.h"

static const uint8_t PIN_LEFT_IN1 = D7;
static const uint8_t PIN_LEFT_IN2 = D8;
static const uint8_t PIN_LEFT_PWM = D9;
static const uint8_t PIN_RIGHT_IN3 = D4;
static const uint8_t PIN_RIGHT_IN4 = D2;
static const uint8_t PIN_RIGHT_PWM = D5;

void chassisMotorsBegin()
{
    pinMode(PIN_LEFT_IN1, OUTPUT);
    pinMode(PIN_LEFT_IN2, OUTPUT);
    pinMode(PIN_LEFT_PWM, OUTPUT);
    pinMode(PIN_RIGHT_IN3, OUTPUT);
    pinMode(PIN_RIGHT_IN4, OUTPUT);
    pinMode(PIN_RIGHT_PWM, OUTPUT);
    chassisMotorsStop();
}

void chassisMotorsStop()
{
    digitalWrite(PIN_LEFT_IN1, LOW);
    digitalWrite(PIN_LEFT_IN2, LOW);
    digitalWrite(PIN_RIGHT_IN3, LOW);
    digitalWrite(PIN_RIGHT_IN4, LOW);
    analogWrite(PIN_LEFT_PWM, 0);
    analogWrite(PIN_RIGHT_PWM, 0);
}

static void driveSide(bool left, int pct)
{
    pct = constrain(pct, -100, 100);
    const uint8_t in1 = left ? PIN_LEFT_IN1 : PIN_RIGHT_IN3;
    const uint8_t in2 = left ? PIN_LEFT_IN2 : PIN_RIGHT_IN4;
    const uint8_t pwm = left ? PIN_LEFT_PWM : PIN_RIGHT_PWM;
    if (pct > 0) {
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
        analogWrite(pwm, map(pct, 0, 100, 0, 255));
    } else if (pct < 0) {
        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);
        analogWrite(pwm, map(-pct, 0, 100, 0, 255));
    } else {
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
        analogWrite(pwm, 0);
    }
}

void chassisMotorsSet(int leftPct, int rightPct)
{
    if (maze::config::kLeftInvert) leftPct = -leftPct;
    if (maze::config::kRightInvert) rightPct = -rightPct;
    driveSide(true, leftPct);
    driveSide(false, rightPct);
}
