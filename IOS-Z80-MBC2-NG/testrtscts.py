#!/usr/bin/python3

import serial, time

s = serial.Serial("/dev/ttyUSB_FT", 115200, xonxoff=False, rtscts=True, timeout=1.0)
time.sleep(0.2)
s.reset_input_buffer()

# Send 50 lines + ^Z (0x1A) EOF
payload = (b"*ABCDEFGHIJKLMNOPQRSTUVWXYZ*\r\n" * 50) + b"\x1a"
s.write(payload)
s.flush()
print(f"Sent {len(payload)} bytes!")
