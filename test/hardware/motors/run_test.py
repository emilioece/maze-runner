"""Run the Nucleo L298N motor bring-up sequence over serial.

    python run_test.py [--port COM6]

Sends 'g' to start, streams output, Ctrl+C or automatic end on RESULT.
Press 's' on the board path by sending stop if interrupted.
"""
import argparse
import sys
import time

import serial
from serial.tools import list_ports


def find_stlink():
    for p in list_ports.comports():
        desc = (p.description or "").lower()
        if "stlink" in desc or "st-link" in desc or "stmicro" in desc:
            return p.device
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--seconds", type=float, default=120.0, help="max time to follow the sequence")
    args = ap.parse_args()

    port = args.port or find_stlink()
    if not port:
        sys.exit("No ST-Link COM port found; pass --port COM6")

    ser = serial.Serial()
    ser.port = port
    ser.baudrate = args.baud
    ser.timeout = 0.3
    ser.dtr = False
    ser.rts = False
    try:
        ser.open()
    except serial.SerialException as exc:
        sys.exit(f"cannot open {port}: {exc}\nClose Mbed Studio / other monitors first.")

    time.sleep(0.5)
    ser.reset_input_buffer()
    ser.write(b"t")
    time.sleep(0.4)
    pre = ser.read(4000).decode(errors="replace")
    if pre.strip():
        print(pre, end="" if pre.endswith("\n") else "\n")

    print(f"=== starting on {port} (g) ===")
    ser.write(b"g")
    ser.flush()

    deadline = time.time() + args.seconds
    try:
        while time.time() < deadline:
            chunk = ser.read(256)
            if not chunk:
                continue
            text = chunk.decode(errors="replace")
            print(text, end="")
            if "RESULT:" in text or "sequence complete" in text:
                time.sleep(0.5)
                print(ser.read(2000).decode(errors="replace"), end="")
                break
    except KeyboardInterrupt:
        print("\nCtrl+C — sending stop")
        ser.write(b"s")
        time.sleep(0.3)
        print(ser.read(1000).decode(errors="replace"), end="")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
