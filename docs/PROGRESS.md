# Bring-up progress

Living check-in log for the next week and a half. Newest rows first. A component is not done until it passes three times in a row and someone other than the author has seen it.

Branch: `MazeSim/Logic`

| Date | Component | Tester | Result | Measured | Notes |
| --- | --- | --- | --- | --- | --- |
| 2026-12-09 | Maze nav logic (sim) | BenLath | WIP | DFS cell search + mms-cpp API | Branch `MazeSim/Logic` (`e4724a4`): `test/mms-cpp` (Mackemaze API + recursive `explore`) and `test/navigation/maze_search.h` (templated DFS: sense/face/advance). Goal hardcoded **(7,5)**. Map `backtrack-test.map` included; binary `mouse` committed. **Not yet wired** to chassis ToF setpoints / 4 cm wheel clearance / gyro yaw. Host review only — no sim or robot run logged yet. Refactor pending (dedupe, thresholds, tests). |
| 2026-12-09 | Motors polarity (chassis) | user | PASS | both inverts off | After remount/rewire: `LEFT_INVERT=false`, `RIGHT_INVERT=false` in dual, solo, and drive_cal. |
| 2026-12-09 | Chassis integration | user | PASS | motors + ToF on chassis | Full harness on robot: motors and 4× VL53L0X pass individual and on-chassis checks after rewire. GY-521 mounted; IMU firmware/tests still TODO. |
| 2026-12-09 | VL53L0X array averages | user | PASS | F 58.1 / L 43.6 / R 52.5 / B 30.9 mm (n=20 each) | `avg_tof.py --port COM4 --samples 20` with plastic target per sensor. Spreads 5–7 mm. Close-range shoebox/plastic — not yet the formal ±5% ruler at 100/300 mm. |
| 2026-12-09 | VL53L0X array | user | PASS | L/R/B solo OK; F OK after aim; stream mm | Flashed `test/hardware/tof_array` on COM4. SDA/SCL were swapped initially. Solo bring-up then address assign. Units mm. |
| 2026-12-08 | VL53L0X array | — | WIP | — | Sketch added; later flashed. XSHUT F D10 / L D11 / R D12 / B D3; addrs 0x30–0x33. |
| 2026-12-08 | Motors polarity | user | PASS | left fwd-first; right needs invert | Bench-calibrated: `LEFT_INVERT=false` (OUT1/2), `RIGHT_INVERT=true` (OUT3/4). Confirmed via `left_only` / `right_only`. |
| 2026-12-06 | Motors (L298N) | user | PASS | both wheels fwd/rev; stop clean | Flashed `test/hardware/motors`. Pins L D7/D8/D9, R D4/D2/D5. Battery on VS, common GND, ENA/ENB jumpers off. Host: `python run_test.py --port COM6`. Still need 2 more witnessed runs for formal close-out. |
| 2026-11-25 | VL53L0X single | user | PASS | ~249 mm first read; stream ~217–257 mm | Wired VCC→3V3, GND, SDA→D14, SCL→D15, XSHUT→D10. Flashed `test/hardware/tof_single` via mbed/D:. All checks PASS (XSHUT off/on, model 0xEE, init, first read). Still need ruler check ±5% at 100 mm and 300 mm, then 3 witnessed runs. |
| 2026-11-25 | VL53L0X single | — | WIP | — | Started bring-up; Nucleo then detected as COM4 + NODE_F401RE. |
| 2026-11-25 | ESP32-S3 camera (ESP-IDF reflash) | user | PASS | capture works after flash | Reflashed updated `firmware/esp32s3_cam` (review fixes). USB UART / CH343 path. |
| 2026-11-25 | PR review follow-ups | — | n/a | — | Host CAPTURE retry, camera fb_get recovery, log level WARN, Arduino JPEG/END checks, platform pins, ToF stream filters. Not a hardware pass. |
| 2026-11-25 | Repo / docs baseline | — | n/a | — | Merged via PR #1. Not a hardware pass. |
| 2026-11-24 | ESP32-S3 camera (ESP-IDF) | user | PASS | GC0308 PID 0x009b; 5 JPEG frames CRC/SOI/EOI OK | Freenove FNK0085 on COM5. |
| 2026-11-24 | ESP32-S3 camera (Arduino) | user | PASS | PSRAM 8192 KB; 30/30 @ 320x240, 20.0 fps | Sketch: `test/hardware/esp32_camera`. |
| 2026-11-24 | VL53L0X single | — | BLOCKED | — | Earlier: wiring was SDA/SCL swapped and XSHUT on D7. |

## Firmware currently on boards

| Board | Firmware | As of |
| --- | --- | --- |
| ESP32-S3 FNK0085 | `firmware/esp32s3_cam` (ESP-IDF), review-fix image | 2026-11-25 |
| Nucleo F401RE | `test/hardware/tof_array` (Arduino / PlatformIO) | 2026-12-09 |

## Current task: MazeSim / nav logic review → physical bridge

**On this branch (Ben):** simulated DFS maze search via mms-cpp + shared `maze_search.h` robot interface.  
**Still needed before robot trust:** wall Open/Wall thresholds from chassis-face cal (**7 cm** body gap = wheel 3 cm + clearance **4 cm** → logged setpoints F137 / B115 / L125 / R149 mm on earlier bring-up), gyro 90° turns for `face()`, and host tests (no Nucleo required).

### Previous: GY-521 MPU-6050 (IMU) bring-up

**Pass criterion:** gyro bias + yaw integration — hand-turn 90° reads about **90 ± 5°**.  
Wiring: VCC **3V3**, GND, SDA **D14**, SCL **D15**, AD0→GND (`0x68`). See [`docs/PINOUT.md`](PINOUT.md). Flat mount, chip up.

### Previous: VL53L0X array (on chassis — OK)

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
python -m platformio device monitor --port COM4 -b 115200
```

Send `t` = full solo+array, `1`/`2`/`3`/`4` = F/L/R/B solo. Stream (after PASS): `F ####  L ####  R ####  B ####  scan_us ######` (mm).

Plastic / ruler averages (one sensor at a time):

```powershell
python avg_tof.py --port COM4 --samples 20
python avg_tof.py --port COM4 --only F --expected 100
```

## Still open / later

### Single ToF ruler close-out (plan step 3)

**Pass criterion:** within 5% of a ruler at **100 mm** and **300 mm** (use `test/hardware/tof_single`).

## Open items

- [x] `avg_tof.py` plastic averages logged (F/L/R/B, n=20) — 2026-12-09
- [x] Motors + ToF working on chassis (individual + integrated checks) — 2026-12-09
- [x] MazeSim/Logic landed (Ben) — mms-cpp + `maze_search.h` — 2026-12-09 (sim/host proof still TODO)
- [ ] Refactor nav: single search path, drop duplicate `Main.cpp` DFS, no committed `mouse` binary
- [ ] Wire wall thresholds to cal leeway (≈7 cm from body / F137 L125 R149 B115 mm) + Unknown band
- [ ] Host unit tests for `maze_search` (fake robot, `backtrack-test.map` scenarios)
- [ ] Physical robot adapter (ToF sense + gyro `face` + cell advance) — blocked on integration firmware
- [ ] **IMU / gyro bring-up** formal close-out (see `test/nucleo-imu-gyro` / merged main if available)
- [ ] ToF ±5% ruler at **100 mm** and **300 mm** per sensor
- [ ] Two more witnessed motor runs (formal close-out)
- [ ] Three consecutive witnessed ToF runs for formal close-out
- [ ] Optional servo pan add-on
- [ ] Decide Nucleo production toolchain (Mbed CE vs STM32Cube HAL)
- [ ] Camera close-out: two more witnessed capture runs if you still want that formal close
