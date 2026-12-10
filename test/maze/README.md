# maze (shared search + sensing config)

Single maze search used by:

- **Simulator:** `test/maze_sim` (Mackemaze)
- **Host tests:** `python test_navigation.py`
- **Nucleo integration:** `test/hardware/maze_nav` + `physical_robot.h`

## Chassis leeway (wired into thresholds)

| Item | Value |
| --- | --- |
| Wheel outboard | 3 cm |
| Clearance past wheel | 4 cm |
| Wall gap from body | **7 cm** |
| Cal setpoints @ 7 cm | F **137** / L **125** / R **149** / B **115** mm |

## Host proof (no robot)

```powershell
cd test\maze
python test_navigation.py
```
