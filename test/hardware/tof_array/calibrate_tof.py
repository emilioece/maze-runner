"""Calibrate VL53L0X readings vs true distance from the chassis — one sensor at a time.

Uses the streaming tof_array firmware (F/L/R/B lines). Default order: Front →
Back → Left → Right. For each sensor you walk the marks (default 5, 10, 15 cm
from that sensor's chassis face), then get offset/scale and a clearance setpoint.

    # Close any other serial monitor first. Flash tof_array if needed.
    python calibrate_tof.py --port COM4
    python calibrate_tof.py --port COM4 --sides F B L R --marks 5,10,15
    python calibrate_tof.py --port COM4 --sides F          # front only
    python calibrate_tof.py --port COM4 --wheel-out 3 --clearance 4 --body-width 15

Marks are centimeters from the chassis body face for that sensor (not wheel outer).
0 cm is skipped by default — VL53L0X usually cannot read that close.
"""
from __future__ import annotations

import argparse
import re
import sys
import time
from dataclasses import dataclass

import serial
from serial.tools import list_ports

STREAM_RE = re.compile(
    r"(?:timeout/oor\s+)?"
    r"F\s+(\d+)\s+L\s+(\d+)\s+R\s+(\d+)\s+B\s+(\d+)",
    re.IGNORECASE,
)
SLOT_INDEX = {"F": 0, "L": 1, "R": 2, "B": 3}
SLOT_LABEL = {
    "F": "FRONT",
    "B": "BACK / rear",
    "L": "LEFT",
    "R": "RIGHT",
}
DEFAULT_ORDER = ("F", "B", "L", "R")


def find_stlink() -> str | None:
    for p in list_ports.comports():
        desc = (p.description or "").lower()
        if "stlink" in desc or "st-link" in desc or "stmicro" in desc:
            return p.device
    return None


def open_port(port: str, baud: int) -> serial.Serial:
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = baud
    ser.timeout = 0.25
    ser.dtr = False
    ser.rts = False
    ser.open()
    time.sleep(0.5)
    ser.reset_input_buffer()
    return ser


def wait_for_stream(ser: serial.Serial, timeout_s: float = 25.0) -> None:
    """Board may reboot on open and run solo+assign before streaming."""
    deadline = time.time() + timeout_s
    buf = ""
    print("Waiting for F/L/R/B stream (send 't' in another monitor if stuck)…")
    while time.time() < deadline:
        raw = ser.read(512)
        if raw:
            buf += raw.decode(errors="replace")
            if STREAM_RE.search(buf):
                print("Stream OK.\n")
                return
            if len(buf) > 8000:
                buf = buf[-4000:]
        time.sleep(0.05)
    sys.exit("No stream yet. Flash tof_array, close other monitors, retry.")


def read_samples(
    ser: serial.Serial, n: int, settle_s: float = 0.3
) -> list[tuple[int, int, int, int]]:
    ser.reset_input_buffer()
    time.sleep(settle_s)
    out: list[tuple[int, int, int, int]] = []
    deadline = time.time() + 15.0 + n * 0.2
    buf = ""
    while len(out) < n and time.time() < deadline:
        raw = ser.read(256)
        if not raw:
            continue
        buf += raw.decode(errors="replace")
        while True:
            m = STREAM_RE.search(buf)
            if not m:
                break
            out.append(tuple(int(m.group(i)) for i in range(1, 5)))  # type: ignore[arg-type]
            buf = buf[m.end() :]
            if len(out) >= n:
                break
    return out


@dataclass
class MarkResult:
    true_cm: float
    avg_mm: float
    n: int
    lo: int
    hi: int


def fit_linear(marks: list[MarkResult]) -> tuple[float, float]:
    """measured_mm ≈ scale * true_mm + offset_mm  (least squares)."""
    xs = [m.true_cm * 10.0 for m in marks]
    ys = [m.avg_mm for m in marks]
    n = len(xs)
    if n < 1:
        return 1.0, 0.0
    if n == 1:
        return 1.0, ys[0] - xs[0]
    mean_x = sum(xs) / n
    mean_y = sum(ys) / n
    var_x = sum((x - mean_x) ** 2 for x in xs)
    if var_x < 1e-9:
        return 1.0, mean_y - mean_x
    cov = sum((x - mean_x) * (y - mean_y) for x, y in zip(xs, ys))
    scale = cov / var_x
    offset = mean_y - scale * mean_x
    return scale, offset


def predict_mm(true_cm: float, scale: float, offset_mm: float) -> float:
    return scale * (true_cm * 10.0) + offset_mm


def true_cm_from_reading(meas_mm: float, scale: float, offset_mm: float) -> float:
    if abs(scale) < 1e-6:
        return float("nan")
    return (meas_mm - offset_mm) / scale / 10.0


def parse_marks(s: str) -> list[float]:
    marks = []
    for part in s.split(","):
        part = part.strip()
        if not part:
            continue
        v = float(part)
        if v <= 0:
            print(f"Skipping mark {v} cm (ToF usually cannot read ~0).")
            continue
        marks.append(v)
    if not marks:
        sys.exit("No usable marks; try --marks 5,10,15")
    return marks


def main() -> None:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("--port", help="ST-Link COM port (default: auto-detect)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--samples", type=int, default=25, help="stream samples per mark")
    ap.add_argument(
        "--sides",
        nargs="+",
        default=list(DEFAULT_ORDER),
        choices=["F", "L", "R", "B", "f", "l", "r", "b"],
        help="sensors one-by-one in this order (default: F B L R)",
    )
    ap.add_argument(
        "--marks",
        default="5,10,15",
        help="comma-separated true distances in cm from chassis side",
    )
    ap.add_argument(
        "--wheel-out",
        type=float,
        default=3.0,
        help="wheel protrusion past chassis body side, cm (each side)",
    )
    ap.add_argument(
        "--clearance",
        type=float,
        default=4.0,
        help="desired free gap past outer wheel face to wall, cm",
    )
    ap.add_argument(
        "--body-width",
        type=float,
        default=15.0,
        help="chassis body width cm (not including wheels)",
    )
    ap.add_argument(
        "--body-length",
        type=float,
        default=21.0,
        help="chassis length cm (reported only)",
    )
    args = ap.parse_args()

    port = args.port or find_stlink()
    if not port:
        sys.exit("No ST-Link COM port found; pass --port COM4")

    # Preserve user order, but if they passed the default set, force F→B→L→R.
    sides_in = [s.upper() for s in args.sides]
    if set(sides_in) == set(DEFAULT_ORDER) and len(sides_in) == len(DEFAULT_ORDER):
        sides = list(DEFAULT_ORDER)
    else:
        sides = sides_in

    marks_cm = parse_marks(args.marks)
    target_from_body_cm = args.wheel_out + args.clearance
    vehicle_width_cm = args.body_width + 2.0 * args.wheel_out
    corridor_cm = vehicle_width_cm + 2.0 * args.clearance

    print(f"Port {port}  samples/mark={args.samples}")
    print(f"One sensor at a time, order: {' → '.join(sides)}")
    print(f"Marks from that sensor's chassis face: {marks_cm} cm")
    print(
        f"Envelope: body {args.body_length:.0f}×{args.body_width:.0f} cm, "
        f"wheels +{args.wheel_out:.0f} cm/side → vehicle width ≈ {vehicle_width_cm:.0f} cm"
    )
    print(
        f"Side setpoint uses wall {target_from_body_cm:.0f} cm from body "
        f"(wheel {args.wheel_out:.0f} + clear {args.clearance:.0f}). "
        f"Front/back use the same distance-from-face number unless you change marks."
    )
    print(
        f"Corridor if both sides match clearance: ≈ {corridor_cm:.0f} cm clear "
        f"(24 cm is tight with 3 cm wheel stick-out)."
    )
    print("Close any other serial monitor first.\n")

    try:
        ser = open_port(port, args.baud)
    except serial.SerialException as exc:
        sys.exit(f"cannot open {port}: {exc}")

    try:
        wait_for_stream(ser)
        results: dict[str, list[MarkResult]] = {s: [] for s in sides}

        for side in sides:
            label = SLOT_LABEL.get(side, side)
            print(f"======== {label} ({side}) ========")
            input(f"Aim the card at the {label} sensor only. Press Enter to start its marks…")
            idx = SLOT_INDEX[side]

            for true_cm in marks_cm:
                input(
                    f"[{side}] Place flat card at {true_cm:g} cm from the "
                    f"{label} chassis face. Press Enter…"
                )
                print(f"[{side}] Sampling…")
                samples = read_samples(ser, args.samples)
                if len(samples) < max(5, args.samples // 3):
                    print(f"  Only got {len(samples)} lines — check stream / wiring.")

                vals = [row[idx] for row in samples if row[idx] < 8000]
                if not vals:
                    print(f"  {side}: no valid samples at {true_cm:g} cm")
                    continue

                avg = sum(vals) / len(vals)
                lo, hi = min(vals), max(vals)
                print(
                    f"  {side} @ {true_cm:g} cm true: "
                    f"n={len(vals)}  avg={avg:.1f} mm  "
                    f"min={lo}  max={hi}  err≈{avg - true_cm * 10:.1f} mm"
                )
                results[side].append(
                    MarkResult(true_cm=true_cm, avg_mm=avg, n=len(vals), lo=lo, hi=hi)
                )

            rows = results[side]
            if rows:
                scale, offset = fit_linear(rows)
                print(f"\n[{side}] measured_mm ≈ {scale:.3f} * true_mm + {offset:.1f}")
                print(f"  {'true_cm':>8}  {'meas_mm':>8}  {'pred_mm':>8}  {'resid_mm':>9}")
                for row in rows:
                    pred = predict_mm(row.true_cm, scale, offset)
                    print(
                        f"  {row.true_cm:8.1f}  {row.avg_mm:8.1f}  {pred:8.1f}  "
                        f"{row.avg_mm - pred:9.1f}"
                    )
                set_mm = predict_mm(target_from_body_cm, scale, offset)
                if side in ("L", "R"):
                    print(
                        f"  Wall-follow setpoint (body→wall {target_from_body_cm:.0f} cm): "
                        f"** {set_mm:.0f} mm ** on {side}"
                    )
                else:
                    print(
                        f"  Stop/setpoint at {target_from_body_cm:.0f} cm from {label} face: "
                        f"** {set_mm:.0f} mm ** on {side}"
                    )
                print(
                    f"  At that reading, calibrated true ≈ "
                    f"{true_cm_from_reading(set_mm, scale, offset):.1f} cm\n"
                )
            else:
                print(f"[{side}] no data\n")

            if side != sides[-1]:
                input(f"{label} done. Press Enter for the next sensor…")

        print("=== All sensors done ===")
        for side in sides:
            rows = results[side]
            if not rows:
                print(f"{side}: no data")
                continue
            scale, offset = fit_linear(rows)
            set_mm = predict_mm(target_from_body_cm, scale, offset)
            print(
                f"{side}: scale={scale:.3f}  offset={offset:.1f} mm  "
                f"setpoint@{target_from_body_cm:.0f}cm → {set_mm:.0f} mm"
            )
        print("Done.")
    except KeyboardInterrupt:
        print("\nAborted.")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
