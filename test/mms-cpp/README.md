# mms-cpp (Mackemaze simulator mouse)

Thin adapter around shared nav in `test/navigation/`:

- Search: `../navigation/maze_search.h`
- Config / ToF leeway constants: `../navigation/maze_config.h`
- Robot: `../navigation/simulator_robot.h`

Build with the [Mackemaze Simulator](https://github.com/mackorone/mms) C++ workflow (point the sim at this folder’s sources). Do **not** commit built `mouse` binaries.

Default goal cell: `(7, 5)` from `maze_config.h` (clamped to maze size).
