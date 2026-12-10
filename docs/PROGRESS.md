# Bring-up progress

Living check-in log for the next week and a half. Newest rows first. A component is not done until it passes three times in a row and someone other than the author has seen it.

Branch: `feature/maze-nav-integration`

| Date | Component | Tester | Result | Measured | Notes |
| --- | --- | --- | --- | --- | --- |
| 2026-12-09 | Maze nav live drivers | user | WIP | `maze_nav` pio SUCCESS | `feature/maze-nav-integration`: ToF + IMU + L298N wired into `PhysicalRobot`. Serial `i`/`w`/`d`/`r`. On-car PASS not logged yet. |
| 2026-12-09 | Maze nav refactor | user | PASS (host/build) | `test_navigation.py` 9/9; stub `maze_nav` pio SUCCESS | Merged PR #2. Folders: `test/maze`, `test/maze_sim`, `test/hardware/maze_nav`. |
| 2026-12-09 | Maze nav logic (sim) | BenLath | WIP | DFS cell search + mms API | Original landing; refactored into shared maze package above. |
| 2026-12-09 | GY-521 yaw (chassis) | user | PASS | hand-turn ~87° (90 ± 5) | `test/hardware/imu`. Flat mount, chip face up. Left turn → **positive** yaw (`YAW_SIGN=+1`). Earlier vertical mount gave ~0°; remounted flat then PASS. |
| 2026-12-09 | VL53L0X chassis-face cal | user | PASS | F/B/L/R setpoints @7 cm → 137 / 115 / 125 / 149 mm | `calibrate_tof.py` marks 5/10/15 cm one sensor at a time (F→B→L→R). Fit: F scale 0.985 offset 68.3; B 0.728 / 64.5; L 0.761 / 72.2; R 0.579 / 108.7. Setpoint = wheel-out 3 cm + clearance 4 cm from body. R scale looks soft — recheck aim/mount before locking wall-follow. |
| 2026-12-09 | Motors polarity (chassis) | user | PASS | both inverts off | After remount/rewire: `LEFT_INVERT=false`, `RIGHT_INVERT=false` in dual, solo, and drive_cal. |
| 2026-12-09 | Chassis integration | user | PASS | motors + ToF on chassis | Full harness on robot: motors and 4× VL53L0X pass individual and on-chassis checks after rewire. GY-521 later flat-mounted + yaw PASS (~87°). |
| 2026-12-09 | VL53L0X array averages | user | PASS | F 58.1 / L 43.6 / R 52.5 / B 30.9 mm (n=20 each) | `avg_tof.py --port COM4 --samples 20` with plastic target per sensor. Spreads 5–7 mm. Close-range shoebox/plastic — not yet the formal ±5% ruler at 100/300 mm. |
| 2026-12-09 | VL53L0X array | user | PASS | L/R/B solo OK; F OK after aim; stream mm | Flashed `test/hardware/tof_array` on COM4. SDA/SCL were swapped initially. Solo bring-up then address assign. Units mm. |
| 2026-12-08 | VL53L0X array | — | WIP | — | Sketch added; later flashed. XSHUT F D10 / L D11 / R D12 / B D3; addrs 0x30–0x33. |
| 2026-12-08 | Motors polarity | user | PASS | left fwd-first; right needs invert | Bench-calibrated: `LEFT_INVERT=false` (OUT1/2), `RIGHT_INVERT=true` (OUT3/4). Confirmed via `left_only` / `right_only`. |
| 2026-12-06 | Motors (L298N) | user | PASS | both wheels fwd/rev; stop clean | Flashed `test/hardware/motors`. Pins L D7/D8/D9, R D4/D2/D5. Battery on VS, common GND, ENA/ENB jumpers off. Host: `python run_test.py --port COM6`. Still need 2 more witnessed motor runs for formal close-out. |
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
| Nucleo F401RE | `test/hardware/imu` or `test/hardware/maze_nav` depending on flash | 2026-12-09 |

## Current task: On-car maze_nav bring-up

**Merged:** PR #2 host/build proof.  
**Now on `feature/maze-nav-integration`:** live ToF + IMU + motors in `test/hardware/maze_nav`.  
**Next proof:** flash → `i` → `w` shows Open/Wall → careful `r` in cardboard maze (wheels clear).

### GY-521 MPU-6050 (IMU) — first PASS logged

**Pass criterion:** hand-turn 90° ≈ **90 ± 5°**. Flat mount, chip up. Left → +yaw.  
Sketch: `test/hardware/imu`.

```powershell
cd test\hardware\imu
python -m platformio run -t upload --upload-port D:
python -m platformio device monitor --port COM4 -b 115200
python test_yaw_math.py
```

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

### Flash + watch (ToF)

```powershell
cd test\hardware\tof_array
python -m platformio run -t upload --upload-port D:
python -m platformio device monitor --port COM4 -b 115200
```

```powershell
python avg_tof.py --port COM4 --samples 20
python calibrate_tof.py --port COM4
```

Logged setpoints for **7 cm** from body (3 cm wheel + 4 cm clear): **F 137 / B 115 / L 125 / R 149 mm**.

### Maze package layout

| Path | Role |
| --- | --- |
| `test/maze/` | Shared search, config, ToF thresholds, host tests |
| `test/maze_sim/` | Mackemaze simulator adapter |
| `test/hardware/maze_nav/` | Nucleo integration sketch |

```powershell
cd test\maze
python test_navigation.py
```

## Still open / later

### Single ToF ruler close-out (plan step 3)

**Pass criterion:** within 5% of a ruler at **100 mm** and **300 mm** (use `test/hardware/tof_single`).

## Open items

- [x] `avg_tof.py` plastic averages logged (F/L/R/B, n=20) — 2026-12-09
- [x] Motors + ToF working on chassis (individual + integrated checks) — 2026-12-09
- [x] `calibrate_tof.py` chassis-face cal @ 5/10/15 cm; 7 cm setpoints F137/B115/L125/R149 mm — 2026-12-09
- [x] **IMU / gyro bring-up** first PASS — flat mount, hand-turn ~87°, left=+yaw — 2026-12-09
- [x] Maze nav host/build proof (9/9 tests + maze_nav pio) — 2026-12-09
- [ ] Live PhysicalRobot drivers (ToF + gyro turn + motor cell advance) on Nucleo
- [ ] Mackemaze run against `backtrack-test.map` (when mms installed)
- [ ] Two more witnessed IMU 90° runs (formal close-out)
- [ ] Recheck **right** ToF aim/mount (cal scale 0.579 vs others ~0.7–1.0)
- [ ] ToF ±5% ruler at **100 mm** and **300 mm** per sensor
- [ ] Two more witnessed motor runs (formal close-out)
- [ ] Three consecutive witnessed ToF runs for formal close-out
- [ ] Optional servo pan add-on
- [ ] Decide Nucleo production toolchain (Mbed CE vs STM32Cube HAL)
- [ ] Camera close-out: two more witnessed capture runs if you still want that formal close
