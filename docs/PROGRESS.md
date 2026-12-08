# Bring-up progress

Living check-in log for the next week and a half. Newest rows first. A component is not done until it passes three times in a row and someone other than the author has seen it.

Branch: `test/nucleo-motors`

| Date | Component | Tester | Result | Measured | Notes |
| --- | --- | --- | --- | --- | --- |
| 2026-12-08 | Motors polarity | user | PASS | left fwd-first; right needs invert | Bench-calibrated: `LEFT_INVERT=false` (OUT1/2), `RIGHT_INVERT=true` (OUT3/4). Confirmed via `left_only` / `right_only`. |
| 2026-12-06 | Motors (L298N) | user | PASS | both wheels fwd/rev; stop clean | Flashed `test/hardware/motors`. Pins L D7/D8/D9, R D4/D2/D5. Battery on VS, common GND, ENA/ENB jumpers off. Host: `python run_test.py --port COM6`. Still need 2 more witnessed runs for formal close-out. |
| 2026-11-25 | VL53L0X single | agent+user | PASS | ~249 mm first read; stream ~217–257 mm | Wired VCC→3V3, GND, SDA→D14, SCL→D15, XSHUT→D10. Flashed `test/hardware/tof_single` via mbed/D:. All checks PASS (XSHUT off/on, model 0xEE, init, first read). Still need ruler check ±5% at 100 mm and 300 mm, then 3 witnessed runs. |
| 2026-11-25 | VL53L0X single | — | WIP | — | Started bring-up; Nucleo then detected as COM4 + NODE_F401RE. |
| 2026-11-25 | ESP32-S3 camera (ESP-IDF reflash) | user | PASS | capture works after flash | Reflashed updated `firmware/esp32s3_cam` (review fixes). USB UART / CH343 path. |
| 2026-11-25 | PR review follow-ups | agent | n/a | — | Host CAPTURE retry, camera fb_get recovery, log level WARN, Arduino JPEG/END checks, platform pins, ToF stream filters. Not a hardware pass. |
| 2026-11-25 | Repo / docs baseline | — | n/a | — | Merged via PR #1. Not a hardware pass. |
| 2026-11-24 | ESP32-S3 camera (ESP-IDF) | agent | PASS | GC0308 PID 0x009b; 5 JPEG frames CRC/SOI/EOI OK | Freenove FNK0085 on COM5. |
| 2026-11-24 | ESP32-S3 camera (Arduino) | agent | PASS | PSRAM 8192 KB; 30/30 @ 320x240, 20.0 fps | Sketch: `test/hardware/esp32_camera`. |
| 2026-11-24 | VL53L0X single | — | BLOCKED | — | Earlier: wiring was SDA/SCL swapped and XSHUT on D7. |

## Firmware currently on boards

| Board | Firmware | As of |
| --- | --- | --- |
| ESP32-S3 FNK0085 | `firmware/esp32s3_cam` (ESP-IDF), review-fix image | 2026-11-25 |
| Nucleo F401RE | `test/hardware/motors` (Arduino / PlatformIO) | 2026-12-06 |

## Current task: dual motors via L298N (verified once)

**Pass criterion:** each wheel spins both directions and stops cleanly (wheels off the floor).

### Wiring

| L298N | Nucleo / pack |
| --- | --- |
| IN1 / IN2 / ENA | **D7 / D8 / D9** (left) |
| IN3 / IN4 / ENB | **D4 / D2 / D5** (right) |
| OUT1–2 / OUT3–4 | left / right motor |
| VS | battery + |
| GND | battery − + Nucleo GND |
| +5V | logic 5 V |

Remove ENA/ENB jumpers. Serial 115200: `g` run, `s` stop, `t` checklist.

```powershell
cd test\hardware\motors
python -m platformio run -t upload --upload-port D:
python run_test.py --port COM6
```

## Next / still open: single VL53L0X ruler close-out (plan step 3)

**Pass criterion:** reading within 5% of a ruler at **100 mm** and **300 mm**.

### Wiring (USB unplugged while you move wires)

| VL53L0X | Nucleo |
| --- | --- |
| VIN | 3V3 |
| GND | GND |
| SDA | **D14** |
| SCL | **D15** |
| XSHUT | **D10** |
| GPIO1 | leave unconnected |

### Flash + watch (after Nucleo shows up as ST-Link / COM port)

```powershell
cd test\hardware\tof_single
python -m platformio run -t upload
python -m platformio device monitor -b 115200
```

Send `t` in the monitor to rerun the PASS/FAIL checks.

## Open items

- [ ] Two more witnessed motor runs (formal close-out)
- [ ] Three consecutive ToF passes + second-person witness (ruler ±5% at 100/300 mm)
- [ ] ToF array (all 3 sensors, address assignment) — plan step 4
- [ ] Decide Nucleo production toolchain (Mbed CE vs STM32Cube HAL)
- [ ] Camera close-out: two more witnessed capture runs if you still want that formal close
