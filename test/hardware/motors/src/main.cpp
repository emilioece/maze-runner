// Dual-motor bring-up through an L298N (no encoders).
// Pass: each wheel spins both ways across the duty range and stops cleanly.
//
// Wiring (from Motor_test_handoff / team pin map):
//   Left  IN1=D7  IN2=D8  ENA=D9(PWM)
//   Right IN3=D4  IN4=D2  ENB=D5(PWM)
//   Common GND: Nucleo + L298N + battery negative. Remove ENA/ENB jumpers.
//
// Serial 115200 on ST-Link COM port:
//   g  run the scripted test (wheels off the floor first)
//   s  emergency stop
//   t  reprint checklist / wait for g again

#include <Arduino.h>

static const uint8_t PIN_LEFT_IN1  = D7;   // PA8
static const uint8_t PIN_LEFT_IN2  = D8;   // PA9
static const uint8_t PIN_LEFT_PWM  = D9;   // PC7  TIM3_CH2
static const uint8_t PIN_RIGHT_IN3 = D4;   // PB5
static const uint8_t PIN_RIGHT_IN4 = D2;   // PA10
static const uint8_t PIN_RIGHT_PWM = D5;   // PB4  TIM3_CH1

// Left motor leads are reversed relative to IN1/IN2; flip in software.
static const bool LEFT_INVERT = false;
static const bool RIGHT_INVERT = false;

static const uint32_t STEP_MS = 800;  // short steps for a responsive first bring-up
static volatile bool stop_requested = false;

static void motor_stop(void)
{
    digitalWrite(PIN_LEFT_IN1, LOW);
    digitalWrite(PIN_LEFT_IN2, LOW);
    digitalWrite(PIN_RIGHT_IN3, LOW);
    digitalWrite(PIN_RIGHT_IN4, LOW);
    digitalWrite(PIN_LEFT_PWM, LOW);
    digitalWrite(PIN_RIGHT_PWM, LOW);
}

// pct is -100..100. Sign is direction; magnitude is duty.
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

    // Bring-up uses full enable (HIGH/LOW), not PWM. Confirms power + IN wiring
    // before TIM3 PWM. Put ENA/ENB jumpers back only if you abandon Nucleo PWM.
    digitalWrite(PIN_LEFT_PWM, left_pct != 0 ? HIGH : LOW);
    digitalWrite(PIN_RIGHT_PWM, right_pct != 0 ? HIGH : LOW);
}

static void poll_stop(void)
{
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == 's' || c == 'S') {
            stop_requested = true;
            motor_stop();
            Serial.println("STOP");
        }
    }
}

static bool hold_ms(uint32_t ms)
{
    uint32_t start = millis();
    while (millis() - start < ms) {
        poll_stop();
        if (stop_requested) return false;
        delay(10);
    }
    return true;
}

static bool step(const char *name, int left_pct, int right_pct, uint32_t ms)
{
    Serial.printf("STEP %s  L=%d%% R=%d%%  %lu ms\n", name, left_pct, right_pct,
                  (unsigned long)ms);
    Serial.flush();
    digitalWrite(LED_BUILTIN, HIGH);
    motor_set(left_pct, right_pct);
    bool ok = hold_ms(ms);
    digitalWrite(LED_BUILTIN, LOW);
    return ok;
}

static void print_checklist(void)
{
    Serial.println();
    Serial.println("=== Motor bring-up (L298N, no encoders) ===");
    Serial.println("Pins: L IN1=D7 IN2=D8 ENA=D9 | R IN3=D4 IN4=D2 ENB=D5");
    Serial.println("Before g:");
    Serial.println("  - ENA and ENB jumpers REMOVED on the L298N");
    Serial.println("  - Common GND: Nucleo + L298N + battery negative");
    Serial.println("  - L298N logic 5V: onboard jumper OR Nucleo 5V -> L298N +5V");
    Serial.println("  - Battery on L298N motor supply VS (approx 9 V); Nucleo on USB");
    Serial.println("  - Chassis clamped, wheels OFF the floor");
    Serial.println("Commands: g=run test  s=stop  t=show this again");
}

static void run_test(void)
{
    stop_requested = false;
    Serial.println();
    Serial.println("RUN starting - press s anytime to abort");
    Serial.flush();

    // Handoff steps 2-3: each side at 20%, forward then reverse.
    if (!step("2a left fwd 20%", 20, 0, STEP_MS)) goto done;
    if (!step("2b left rev 20%", -20, 0, STEP_MS)) goto done;
    motor_stop();
    if (!hold_ms(500)) goto done;

    if (!step("3a right fwd 20%", 0, 20, STEP_MS)) goto done;
    if (!step("3b right rev 20%", 0, -20, STEP_MS)) goto done;
    motor_stop();
    if (!hold_ms(500)) goto done;

    // Step 4: quick duty spots (full enable bring-up; skip long 10% sweep).
    if (!step("4a left 50%", 50, 0, STEP_MS)) goto done;
    if (!step("4b left 100%", 100, 0, STEP_MS)) goto done;
    motor_stop();
    if (!hold_ms(300)) goto done;
    if (!step("4c right 50%", 0, 50, STEP_MS)) goto done;
    if (!step("4d right 100%", 0, 100, STEP_MS)) goto done;
    motor_stop();
    if (!hold_ms(300)) goto done;

    // Step 5: both forward 50%.
    if (!step("5 both fwd 50%", 50, 50, STEP_MS)) goto done;

    // Step 6: stop — direction low, duty 0.
    Serial.println("STEP 6 stop");
    motor_stop();
    Serial.println("RESULT: sequence complete - log PASS/FAIL per step in docs/PROGRESS.md");
    Serial.println("Note lowest duty that each motor started turning.");
    print_checklist();
    return;

done:
    motor_stop();
    if (stop_requested) {
        Serial.println("RESULT: ABORTED");
    }
    print_checklist();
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
    motor_stop();
    delay(400);
    // Blink so you know this firmware is alive even if motors are dead.
    for (int i = 0; i < 3; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(100);
        digitalWrite(LED_BUILTIN, LOW);
        delay(100);
    }
    print_checklist();
}

void loop()
{
    // Do not call poll_stop() here: it drains the RX buffer and would eat 'g'/'t'.
    if (!Serial.available()) return;
    char c = (char)Serial.read();
    if (c == 'g' || c == 'G') {
        run_test();
    } else if (c == 't' || c == 'T') {
        print_checklist();
    } else if (c == 's' || c == 'S') {
        stop_requested = true;
        motor_stop();
        Serial.println("STOP");
    }
}
