// Single motor test: forward 3 s, then reverse 3 s, then stop.
// Side is picked at build time (see platformio.ini):
//   [env:left_only]  -DMOTOR_SIDE_LEFT   IN1=D7 IN2=D8 ENA=D9
//   [env:right_only] -DMOTOR_SIDE_RIGHT  IN3=D4 IN4=D2 ENB=D5
// Full enable, no PWM. Serial 115200: g = run, s = stop, t = show help.

#include <Arduino.h>

#if defined(MOTOR_SIDE_LEFT)
static const char *SIDE = "left";
static const uint8_t PIN_IN_A = D7;  // IN1 PA8
static const uint8_t PIN_IN_B = D8;  // IN2 PA9
static const uint8_t PIN_EN   = D9;  // ENA PC7
static const bool INVERT = true;     // left leads reversed vs IN1/IN2
#elif defined(MOTOR_SIDE_RIGHT)
static const char *SIDE = "right";
static const uint8_t PIN_IN_A = D4;  // IN3 PB5
static const uint8_t PIN_IN_B = D2;  // IN4 PA10
static const uint8_t PIN_EN   = D5;  // ENB PB4
static const bool INVERT = true;     // right leads reversed vs IN3/IN4
#else
#error "Define MOTOR_SIDE_LEFT or MOTOR_SIDE_RIGHT"
#endif

static const uint32_t RUN_MS = 3000;
static bool stop_requested = false;

static void motor_stop(void)
{
    digitalWrite(PIN_IN_A, LOW);
    digitalWrite(PIN_IN_B, LOW);
    digitalWrite(PIN_EN, LOW);
}

static void motor_drive(int dir)
{
    if (INVERT) dir = -dir;
    digitalWrite(PIN_IN_A, dir > 0 ? HIGH : LOW);
    digitalWrite(PIN_IN_B, dir < 0 ? HIGH : LOW);
    digitalWrite(PIN_EN, dir != 0 ? HIGH : LOW);
}

static bool hold_ms(uint32_t ms)
{
    uint32_t start = millis();
    while (millis() - start < ms) {
        while (Serial.available()) {
            char c = (char)Serial.read();
            if (c == 's' || c == 'S') {
                stop_requested = true;
                motor_stop();
                Serial.println("STOP");
                return false;
            }
        }
        delay(10);
    }
    return true;
}

static void print_help(void)
{
    Serial.println();
    Serial.printf("=== %s motor only (fwd 3 s, rev 3 s) ===\n", SIDE);
    Serial.println("Commands: g=run  s=stop  t=help");
}

static void run_test(void)
{
    stop_requested = false;
    Serial.println();
    Serial.println("RUN starting - press s anytime to abort");

    Serial.printf("STEP %s fwd 3000 ms\n", SIDE);
    digitalWrite(LED_BUILTIN, HIGH);
    motor_drive(1);
    bool ok = hold_ms(RUN_MS);

    if (ok) {
        motor_stop();
        hold_ms(300);  // brief coast before reversing
    }
    if (ok && !stop_requested) {
        Serial.printf("STEP %s rev 3000 ms\n", SIDE);
        motor_drive(-1);
        ok = hold_ms(RUN_MS);
    }

    motor_stop();
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("STEP stop");
    Serial.println(ok && !stop_requested ? "RESULT: sequence complete" : "RESULT: ABORTED");
    print_help();
}

void setup()
{
    Serial.begin(115200);
    pinMode(PIN_IN_A, OUTPUT);
    pinMode(PIN_IN_B, OUTPUT);
    pinMode(PIN_EN, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    motor_stop();
    delay(400);
    print_help();
}

void loop()
{
    if (!Serial.available()) return;
    char c = (char)Serial.read();
    if (c == 'g' || c == 'G') {
        run_test();
    } else if (c == 't' || c == 'T') {
        print_help();
    } else if (c == 's' || c == 'S') {
        motor_stop();
        Serial.println("STOP");
    }
}
