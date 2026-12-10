"""Host tests for nav thresholds + DFS (no Nucleo / no mms).

    python test_navigation.py
"""

from __future__ import annotations

import unittest

from maze_config import (
    CLEARANCE_CM,
    SETPOINT_FRONT_MM,
    SETPOINT_LEFT_MM,
    SETPOINT_RIGHT_MM,
    WALL_GAP_FROM_BODY_CM,
    WHEEL_OUT_CM,
)
from maze_search import Cell, Direction, Edge, Result, Walls, search
from walls_from_tof import Edge as SenseEdge
from walls_from_tof import edge_from_range_mm, walls_from_tof_mm


class GridRobot:
    """Perfect open-grid robot for DFS reachability tests."""

    def __init__(self, width: int, height: int, blocked_front: set[tuple[int, int, int]] | None = None):
        # blocked_front: (x, y, heading) has a wall ahead
        self.width = width
        self.height = height
        self.blocked = blocked_front or set()
        self.heading = Direction.North
        self.x = 0
        self.y = 0
        self.path: list[tuple[int, int]] = [(0, 0)]

    def _neighbor(self, direction: Direction) -> tuple[int, int]:
        dx = (0, 1, 0, -1)
        dy = (1, 0, -1, 0)
        return self.x + dx[direction], self.y + dy[direction]

    def sense(self) -> Walls:
        def edge_for(direction: Direction) -> Edge:
            nx, ny = self._neighbor(direction)
            if not (0 <= nx < self.width and 0 <= ny < self.height):
                return Edge.Wall
            if (self.x, self.y, int(direction)) in self.blocked:
                return Edge.Wall
            return Edge.Open

        h = int(self.heading)
        return Walls(
            front=edge_for(Direction(h)),
            left=edge_for(Direction((h + 3) % 4)),
            right=edge_for(Direction((h + 1) % 4)),
        )

    def face(self, direction: Direction) -> bool:
        self.heading = direction
        return True

    def advance_one_cell(self) -> bool:
        if self.sense().front is Edge.Wall:
            return False
        nx, ny = self._neighbor(self.heading)
        self.x, self.y = nx, ny
        self.path.append((nx, ny))
        return True


class TestConfigAndWalls(unittest.TestCase):
    def test_leeway_matches_bringup(self):
        self.assertEqual(WHEEL_OUT_CM, 3)
        self.assertEqual(CLEARANCE_CM, 4)
        self.assertEqual(WALL_GAP_FROM_BODY_CM, 7)

    def test_wall_at_setpoint(self):
        self.assertEqual(edge_from_range_mm(SETPOINT_FRONT_MM, SETPOINT_FRONT_MM), SenseEdge.Wall)
        self.assertEqual(edge_from_range_mm(SETPOINT_LEFT_MM - 10, SETPOINT_LEFT_MM), SenseEdge.Wall)

    def test_open_beyond_slack(self):
        self.assertEqual(edge_from_range_mm(SETPOINT_RIGHT_MM + 50, SETPOINT_RIGHT_MM), SenseEdge.Open)

    def test_unknown_band(self):
        # Just above wall slack, below open slack
        mm = SETPOINT_FRONT_MM + 30
        self.assertEqual(edge_from_range_mm(mm, SETPOINT_FRONT_MM), SenseEdge.Unknown)

    def test_walls_bundle_uses_per_sensor_setpoints(self):
        f, l, r = walls_from_tof_mm(50, 50, 50)
        self.assertEqual(f, SenseEdge.Wall)
        self.assertEqual(l, SenseEdge.Wall)
        self.assertEqual(r, SenseEdge.Wall)


class TestSearch(unittest.TestCase):
    def test_open_grid_reaches_goal(self):
        robot = GridRobot(4, 3)
        result = search(robot, 4, 3, Cell(3, 2))
        self.assertEqual(result, Result.ReachedGoal)
        self.assertEqual((robot.x, robot.y), (3, 2))

    def test_goal_out_of_bounds(self):
        robot = GridRobot(2, 2)
        self.assertEqual(search(robot, 2, 2, Cell(5, 5)), Result.Unreachable)

    def test_blocked_corridor_unreachable(self):
        # Start (0,0) facing North; wall blocks every escape → unreachable after explore
        blocked = {
            (0, 0, int(Direction.North)),
            (0, 0, int(Direction.East)),
            (0, 0, int(Direction.West)),
            (0, 0, int(Direction.South)),
        }
        robot = GridRobot(3, 3, blocked)
        self.assertEqual(search(robot, 3, 3, Cell(2, 2)), Result.Unreachable)

    def test_need_observation_on_unknown(self):
        class UnknownRobot:
            def sense(self) -> Walls:
                return Walls(Edge.Unknown, Edge.Unknown, Edge.Unknown)

            def face(self, direction: Direction) -> bool:
                return True

            def advance_one_cell(self) -> bool:
                return True

        self.assertEqual(
            search(UnknownRobot(), 3, 3, Cell(1, 1)), Result.NeedObservation
        )


if __name__ == "__main__":
    unittest.main()
