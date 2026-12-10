# Navigation (shared)

Single maze search used by:

- **Simulator:** `test/mms-cpp` (Mackemaze)
- **Host tests:** `python test_navigation.py`
- **Future Nucleo integration:** `physical_robot.h` + `test/hardware/maze_nav`

## Chassis leeway (wired into thresholds)

| Item | Value |
| --- | --- |
| Wheel outboard | 3 cm |
| Clearance past wheel | 4 cm |
| Wall gap from body | **7 cm** |
| Cal setpoints @ 7 cm | F **137** / L **125** / R **149** / B **115** mm |

`walls_from_tof.h` maps mm → Wall / Open / Unknown using those setpoints.

## Host proof (no robot)

```powershell
cd test\navigation
python test_navigation.py
```
