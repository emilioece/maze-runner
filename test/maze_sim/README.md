# maze_sim (Mackemaze simulator mouse)

Thin adapter around shared logic in `test/maze/`:

- Search: `../maze/maze_search.h`
- Config / ToF leeway constants: `../maze/maze_config.h`
- Robot: `../maze/simulator_robot.h`

Build with the [Mackemaze Simulator](https://github.com/mackorone/mms) C++ workflow (point the sim at this folder). Do **not** commit built `mouse` binaries.

Default goal cell: `(7, 5)` from `maze_config.h` (clamped to maze size).
