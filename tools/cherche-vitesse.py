#!/usr/bin/env python3
"""Écoute la THEA1200 (fa_serie en marche) à plusieurs vitesses et dit laquelle est la bonne."""
import sys, time, serial
port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
for b in (115200, 57600, 38400, 19200, 9600, 4800, 2400):
    u = serial.Serial(port, b, timeout=0.2)
    u.reset_input_buffer(); t = time.time(); d = b''
    while time.time() - t < 11: d += u.read(256)
    u.close()
    print(f"{b:6} bauds : {'TROUVÉ ' if b'bonjour' in d else '       '} {len(d):4} octets  {d[:60]!r}")
