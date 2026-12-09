# Bring-up progress

Living check-in log for the next week and a half. Newest rows first. A component is not done until it passes three times in a row and someone other than the author has seen it.

Branch: `test/nucleo-tof-array`

| Date | Component | Tester | Result | Measured | Notes |
| --- | --- | --- | --- | --- | --- |
| 2026-12-08 | VL53L0X array | — | WIP | — | Sketch added at `test/hardware/tof_array` (not flashed yet). 4 fixed sensors: XSHUT F D10 / L D11 / R D12 / B D3; addrs 0x30–0x33. Servo pan deferred. |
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

## Current task: VL53L0X array (4 fixed sensors)

**Pass criterion:** all 4 sensors get distinct I2C addresses and each returns a plausible reading. Ruler ±5% can stay per-sensor.

### Wiring (USB unplugged while moving wires)

| Signal | Nucleo |
| --- | --- |
| SDA / SCL | **D14 / D15** |
| VIN / GND | **3V3 / GND** |
| XSHUT front | **D10** → addr `0x30` |
| XSHUT left | **D11** → addr `0x31` |
| XSHUT right | **D12** → addr `0x32` |
| XSHUT rear | **D3** → addr `0x33` |
| GPIO1 | leave unconnected on all |

Servo pan is optional / out of this MVP.

### Flash + watch

```powershell
cd test\hardware\tof_array
python -m platformio run -t upload --upload-port D:
python -m platformio device monitor -b 115200
```

Send `t` to rerun PASS/FAIL. Stream line: `F ####  L ####  R ####  B ####  scan_us ######`.

## Still open / later

### Single ToF ruler close-out (plan step 3)

**Pass criterion:** within 5% of a ruler at **100 mm** and **300 mm** (use `test/hardware/tof_single`).

## Open items

- [ ] Flash + bench-verify `test/hardware/tof_array` (4 addresses + stream)
- [ ] Two more witnessed motor runs (formal close-out)
- [ ] Three consecutive single-ToF passes + second-person witness (ruler ±5% at 100/300 mm)
- [ ] IMU / gyro bring-up (after mount)
- [ ] Optional servo pan add-on
- [ ] Decide Nucleo production toolchain (Mbed CE vs STM32Cube HAL)
- [ ] Camera close-out: two more witnessed capture runs if you still want that formal close
