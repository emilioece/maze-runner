"""Unit tests for IMU yaw math (no hardware).

    python -m pytest test/hardware/imu/test_yaw_math.py
    python test/hardware/imu/test_yaw_math.py
"""

from __future__ import annotations

import unittest

from yaw_math import (
    bias_from_samples,
    integrate_yaw,
    pass_90_criterion,
    raw_to_dps,
    wrap_yaw_deg,
)


class TestYawMath(unittest.TestCase):
    def test_raw_to_dps_zero_bias(self):
        # 131 LSB == 1 dps at ±250 full-scale
        self.assertAlmostEqual(raw_to_dps(131), 1.0, places=5)
        self.assertAlmostEqual(raw_to_dps(-131), -1.0, places=5)

    def test_raw_to_dps_subtracts_bias(self):
        self.assertAlmostEqual(raw_to_dps(131, bias_dps=0.5), 0.5, places=5)

    def test_bias_from_still_samples(self):
        # constant raw offset → bias in dps
        samples = [262] * 20  # 262/131 == 2.0
        self.assertAlmostEqual(bias_from_samples(samples), 2.0, places=5)

    def test_integrate_90_left_positive(self):
        yaw = 0.0
        # 90 dps × 10 × 0.1 s → +90 (dt must stay ≤0.25 like firmware)
        for _ in range(10):
            yaw = integrate_yaw(yaw, gz_dps=90.0, dt_s=0.1, sign=1.0)
        self.assertAlmostEqual(yaw, 90.0, places=5)
        self.assertTrue(pass_90_criterion(yaw))

    def test_integrate_right_negative(self):
        yaw = 0.0
        for _ in range(10):
            yaw = integrate_yaw(yaw, gz_dps=-90.0, dt_s=0.1, sign=1.0)
        self.assertAlmostEqual(yaw, -90.0, places=5)
        self.assertTrue(pass_90_criterion(yaw))

    def test_dt_guard_replaces_huge_dt(self):
        # dt>0.25 should clamp to 0.01 → small step
        yaw = integrate_yaw(0.0, gz_dps=90.0, dt_s=5.0, sign=1.0)
        self.assertAlmostEqual(yaw, 0.9, places=5)

    def test_wrap_yaw(self):
        self.assertAlmostEqual(wrap_yaw_deg(190.0), -170.0, places=5)
        self.assertAlmostEqual(wrap_yaw_deg(-190.0), 170.0, places=5)

    def test_pass_window(self):
        self.assertTrue(pass_90_criterion(87.0))
        self.assertTrue(pass_90_criterion(-87.0))
        self.assertTrue(pass_90_criterion(90.0))
        self.assertFalse(pass_90_criterion(80.0))
        self.assertFalse(pass_90_criterion(0.0))


if __name__ == "__main__":
    unittest.main()
