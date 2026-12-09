"""Average VL53L0X readings one sensor at a time (plastic / ruler target).

Requires the tof_array firmware (solo commands 1=F 2=L 3=R 4=B).

    python avg_tof.py --port COM4
    python avg_tof.py --port COM4 --samples 25 --expected 100
    python avg_tof.py --port COM4 --only F

For each sensor: place your plastic target, press Enter, script takes N solos
and prints avg / min / max in mm. If --expected is set, also prints ±5% PASS/FAIL.
"""
from __future__ import annotations

import argparse
import re
import sys
import time

import serial
from serial.tools import list_ports

SLOTS = (
    ("F", "1", "front", "D10"),
    ("L", "2", "left", "D11"),
    ("R", "3", "right", "D12"),
    ("B", "4", "rear", "D3"),
)

PASS_RE = re.compile(
    r"\[PASS\]\s+solo\s+[FLRB].*?first\s+(\d+)\s+mm",
    re.IGNORECASE | re.DOTALL,
)
FAIL_RE = re.compile(r"\[FAIL\]\s+solo\s+[FLRB]", re.IGNORECASE)
RESULT_RE = re.compile(r"RESULT:\s+(PASS|FAIL)")


def find_stlink():
    for p in list_ports.comports():
        desc = (p.description or "").lower()
        if "stlink" in desc or "st-link" in desc or "stmicro" in desc:
            return p.device
    return None


def open_port(port: str, baud: int) -> serial.Serial:
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = baud
    ser.timeout = 0.4
    ser.dtr = False
    ser.rts = False
    ser.open()
    time.sleep(0.4)
    ser.reset_input_buffer()
    return ser


def read_until(ser: serial.Serial, deadline: float) -> str:
    chunks: list[str] = []
    while time.time() < deadline:
        raw = ser.read(512)
        if raw:
            chunks.append(raw.decode(errors="replace"))
            text = "".join(chunks)
            if RESULT_RE.search(text):
                # grab a little trailing data
                time.sleep(0.15)
                more = ser.read(1024)
                if more:
                    chunks.append(more.decode(errors="replace"))
                break
    return "".join(chunks)


def one_sample(ser: serial.Serial, cmd: str, timeout_s: float = 6.0) -> int | None:
    ser.reset_input_buffer()
    ser.write(cmd.encode("ascii"))
    ser.flush()
    text = read_until(ser, time.time() + timeout_s)
    m = PASS_RE.search(text)
    if m:
        return int(m.group(1))
    if FAIL_RE.search(text) or "RESULT: FAIL" in text:
        return None
    # Last chance: any "first NNN mm"
    m2 = re.search(r"first\s+(\d+)\s+mm", text)
    return int(m2.group(1)) if m2 else None


def summarize(name: str, samples: list[int], expected: float | None) -> None:
    if not samples:
        print(f"  {name}: no valid samples")
        return
    avg = sum(samples) / len(samples)
    lo, hi = min(samples), max(samples)
    print(f"  {name}: n={len(samples)}  avg={avg:.1f} mm  min={lo}  max={hi}  spread={hi - lo} mm")
    if expected is not None and expected > 0:
        tol = 0.05 * expected
        ok = abs(avg - expected) <= tol
        print(
            f"       vs expected {expected:.0f} mm (±5% → {expected - tol:.1f}..{expected + tol:.1f}): "
            f"{'PASS' if ok else 'FAIL'}"
        )


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="ST-Link COM port (default: auto-detect)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--samples", type=int, default=20, help="solos per sensor")
    ap.add_argument("--expected", type=float, help="ruler distance in mm for ±5%% check")
    ap.add_argument("--only", choices=["F", "L", "R", "B", "f", "l", "r", "b"], help="test one sensor")
    args = ap.parse_args()

    port = args.port or find_stlink()
    if not port:
        sys.exit("No ST-Link COM port found; pass --port COM4")

    only = args.only.upper() if args.only else None
    slots = [s for s in SLOTS if only is None or s[0] == only]

    print(f"Port {port}  samples/sensor={args.samples}")
    if args.expected:
        print(f"Expected target distance: {args.expected:.0f} mm (±5%)")
    print("Close any other serial monitor first.\n")

    try:
        ser = open_port(port, args.baud)
    except serial.SerialException as exc:
        sys.exit(f"cannot open {port}: {exc}")

    try:
        for key, cmd, label, xshut in slots:
            input(
                f"Place plastic/ruler target in front of {label.upper()} "
                f"(XSHUT {xshut}). Press Enter when ready… "
            )
            print(f"Sampling {label} ({key})…")
            vals: list[int] = []
            for i in range(args.samples):
                mm = one_sample(ser, cmd)
                if mm is None:
                    print(f"  sample {i + 1}/{args.samples}: FAIL")
                else:
                    print(f"  sample {i + 1}/{args.samples}: {mm} mm")
                    vals.append(mm)
                time.sleep(0.05)
            summarize(key, vals, args.expected)
            print()
        print("Done.")
    except KeyboardInterrupt:
        print("\nAborted.")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
