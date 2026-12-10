"""Mirror of walls_from_tof.h — keep in sync."""

from __future__ import annotations

from enum import Enum

from maze_config import (
    OPEN_SLACK_MM,
    SETPOINT_FRONT_MM,
    SETPOINT_LEFT_MM,
    SETPOINT_RIGHT_MM,
    WALL_SLACK_MM,
)


class Edge(Enum):
    Unknown = 0
    Open = 1
    Wall = 2


def edge_from_range_mm(mm: int, setpoint_mm: int) -> Edge:
    if mm <= 0 or mm >= 8000:
        return Edge.Unknown
    if mm <= setpoint_mm + WALL_SLACK_MM:
        return Edge.Wall
    if mm >= setpoint_mm + OPEN_SLACK_MM:
        return Edge.Open
    return Edge.Unknown


def walls_from_tof_mm(front_mm: int, left_mm: int, right_mm: int) -> tuple[Edge, Edge, Edge]:
    return (
        edge_from_range_mm(front_mm, SETPOINT_FRONT_MM),
        edge_from_range_mm(left_mm, SETPOINT_LEFT_MM),
        edge_from_range_mm(right_mm, SETPOINT_RIGHT_MM),
    )
