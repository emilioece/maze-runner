# Nucleo F401RE pinout (living)

Canonical wiring for the maze robot bring-up. Firmware under `test/hardware/` must match this file.  
Longer background: [`docs/archive/maze-robot-team-plan.md`](archive/maze-robot-team-plan.md).

Arduino **D#** labels are what you use on the Nucleo headers.

## Power (one ~9 V pack, no buck)

| From | To |
| --- | --- |
| Pack **+** | L298N **VS** (+12V motor supply) **and** Nucleo **VIN** |
| Pack **−** | **Common GND**: L298N GND, Nucleo GND, all sensors |
| Nucleo jumper **JP5** | **E5V** (battery / VIN power, not USB-only U5V) |
| Nucleo **3V3** | All VL53L0X VIN + GY-521 VCC |
| Do **not** | Put pack voltage on Nucleo **5V** or **3V3** |

## I2C bus (shared)

| Signal | Nucleo | Notes |
| --- | --- | --- |
| SDA | **D14** | All ToFs + MPU-6050 |
| SCL | **D15** | |

## VL53L0X ×4 (`test/hardware/tof_array`)

| Sensor | XSHUT | I2C addr after boot |
| --- | --- | --- |
| Front | **D10** | `0x30` |
| Left | **D11** | `0x31` |
| Right | **D12** | `0x32` |
| Rear | **D3** | `0x33` |

Each module: **VIN→3V3**, **GND→GND**, **SDA→D14**, **SCL→D15**, **GPIO1** unconnected.  
Default power-up address before XSHUT assign: `0x29`.

## GY-521 MPU-6050 (IMU)

| GY-521 | Nucleo |
| --- | --- |
| VCC | **3V3** |
| GND | **GND** |
| SDA | **D14** |
| SCL | **D15** |
| AD0 | **GND** → addr **`0x68`** (or 3V3 → `0x69`) |
| INT / XDA / XCL | leave unconnected for now |

Mount **flat** (chip / sensor face **up**, PCB parallel to floor). Vertical mount breaks yaw (Z is not up). Keep clear of ToF windows / beam cones.

## L298N motors (`test/hardware/motors`)

| Function | Nucleo | L298N |
| --- | --- | --- |
| Left IN1 | **D7** | IN1 |
| Left IN2 | **D8** | IN2 |
| Left enable | **D9** | ENA (jumper **off**) |
| Right IN3 | **D4** | IN3 |
| Right IN4 | **D2** | IN4 |
| Right enable | **D5** | ENB (jumper **off**) |
| Left motor | — | OUT1 / OUT2 |
| Right motor | — | OUT3 / OUT4 |

Software polarity (chassis): `LEFT_INVERT=false`, `RIGHT_INVERT=false`.

## Optional / reserved

| Function | Nucleo | Notes |
| --- | --- | --- |
| Servo PWM | **D6** | Optional pan — not in MVP |
| USER button | blue **USER** (PC13) | `drive_cal` start / abort |
| ST-Link UART | PA2 / PA3 | Do not repurpose (serial debug) |
| Onboard LED | PA5 / D13 | Avoid as a motor pin |

## Quick conflict check

| Pins in use | Role |
| --- | --- |
| D2, D4, D5, D7, D8, D9 | Motors |
| D3, D10, D11, D12 | ToF XSHUT |
| D14, D15 | I2C |
| D6 | Servo (optional, free if unused) |
| VIN, 3V3, GND, 5V | Power (5V not used as pack input) |
