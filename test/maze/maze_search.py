"""Host-side DFS mirroring maze_search.h (left / straight / right preference)."""

from __future__ import annotations

from dataclasses import dataclass
from enum import Enum, auto
from typing import Protocol


class Direction(int, Enum):
    North = 0
    East = 1
    South = 2
    West = 3


class Edge(Enum):
    Unknown = auto()
    Open = auto()
    Wall = auto()


class Result(Enum):
    ReachedGoal = auto()
    Unreachable = auto()
    NeedObservation = auto()
    MotionFailed = auto()


@dataclass(frozen=True)
class Cell:
    x: int
    y: int


@dataclass(frozen=True)
class Walls:
    front: Edge
    left: Edge
    right: Edge


class Robot(Protocol):
    def sense(self) -> Walls: ...
    def face(self, direction: Direction) -> bool: ...
    def advance_one_cell(self) -> bool: ...


DX = (0, 1, 0, -1)
DY = (1, 0, -1, 0)
REL_PREFER = (3, 0, 1)  # left, straight, right


def search(robot: Robot, width: int, height: int, goal: Cell) -> Result:
    if width <= 0 or height <= 0:
        return Result.Unreachable
    if not (0 <= goal.x < width and 0 <= goal.y < height):
        return Result.Unreachable

    visited = [False] * (width * height)
    # path entries: (cell, direction_to_parent)
    path: list[tuple[Cell, int]] = [(Cell(0, 0), -1)]
    visited[0] = True
    heading = Direction.North

    while path:
        cell, direction_to_parent = path[-1]
        if cell.x == goal.x and cell.y == goal.y:
            return Result.ReachedGoal

        sensed = robot.sense()
        edges = [Edge.Unknown] * 4
        edges[heading] = sensed.front
        edges[(heading + 3) % 4] = sensed.left
        edges[(heading + 1) % 4] = sensed.right

        unresolved = False
        next_direction = -1
        next_cell = Cell(0, 0)

        for rel in REL_PREFER:
            direction = (heading + rel) % 4
            neighbor = Cell(cell.x + DX[direction], cell.y + DY[direction])
            if not (0 <= neighbor.x < width and 0 <= neighbor.y < height):
                continue
            if visited[neighbor.y * width + neighbor.x]:
                continue
            e = edges[direction]
            if e is Edge.Open:
                next_direction = direction
                next_cell = neighbor
                break
            unresolved = unresolved or e is Edge.Unknown

        for direction in range(4):
            neighbor = Cell(cell.x + DX[direction], cell.y + DY[direction])
            if not (0 <= neighbor.x < width and 0 <= neighbor.y < height):
                continue
            if visited[neighbor.y * width + neighbor.x]:
                continue
            unresolved = unresolved or edges[direction] is Edge.Unknown

        backtracking = next_direction < 0
        if backtracking:
            if unresolved:
                return Result.NeedObservation
            if direction_to_parent < 0:
                return Result.Unreachable
            next_direction = direction_to_parent

        if not robot.face(Direction(next_direction)):
            return Result.MotionFailed
        heading = Direction(next_direction)

        front = robot.sense().front
        if front is Edge.Unknown:
            return Result.NeedObservation
        if front is Edge.Wall or not robot.advance_one_cell():
            return Result.MotionFailed

        if backtracking:
            path.pop()
        else:
            visited[next_cell.y * width + next_cell.x] = True
            path.append((next_cell, (heading + 2) % 4))

    return Result.Unreachable
