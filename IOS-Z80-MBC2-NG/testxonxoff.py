#!/usr/bin/python3

import serial, time

s = serial.Serial("/dev/ttyUSB_FT", 115200, xonxoff=True, rtscts=False, timeout=1.0)
time.sleep(0.2)
s.reset_input_buffer()

# Send 512 lines of 32 char (= 16 KB) + ^Z (0x1A) as EOF
payload = (b"**ABCDEFGHIJKLMNOPQRSTUVWXYZ**\r\n" * 512) + b"\x1a"

start_time = time.perf_counter()
s.write(payload)
s.flush()
elapsed = time.perf_counter() - start_time

bps = (len(payload) * 10) / elapsed  # 10 bits per byte (8N1)
print(f"Sent {len(payload)} bytes in {elapsed:.4f} s ({len(payload) / elapsed:.1f} B/s, ~{bps:.0f} bps)")
