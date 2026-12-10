"""Host-side yaw helpers mirroring test/hardware/imu firmware logic.

Keep these in sync with src/main.cpp (gyro Z integrate + wrap).
"""

from __future__ import annotations

GYRO_LSB_PER_DPS = 131.0
YAW_SIGN = 1.0


def raw_to_dps(gz_raw: int, bias_dps: float = 0.0) -> float:
    return (gz_raw / GYRO_LSB_PER_DPS) - bias_dps


def integrate_yaw(yaw_deg: float, gz_dps: float, dt_s: float, sign: float = YAW_SIGN) -> float:
    if dt_s <= 0.0 or dt_s > 0.25:
        dt_s = 0.01
    return yaw_deg + sign * gz_dps * dt_s


def wrap_yaw_deg(yaw_deg: float) -> float:
    while yaw_deg > 180.0:
        yaw_deg -= 360.0
    while yaw_deg < -180.0:
        yaw_deg += 360.0
    return yaw_deg


def bias_from_samples(raw_samples: list[int]) -> float:
    if not raw_samples:
        raise ValueError("need samples")
    mean_raw = sum(raw_samples) / len(raw_samples)
    return mean_raw / GYRO_LSB_PER_DPS


def pass_90_criterion(yaw_deg: float, tol_deg: float = 5.0) -> bool:
    return abs(abs(yaw_deg) - 90.0) <= tol_deg
