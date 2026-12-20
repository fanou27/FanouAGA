#!/bin/bash
# Test du câblage sans l'Amiga : la Pico (firmware debugprobe) branchée sur la TOUR.
# /dev/ttyUSB0 (adaptateur) <-> fils <-> Pico <-> /dev/ttyACM0
ACM=${1:-/dev/ttyACM0}
USB=${2:-/dev/ttyUSB0}
for p in "$ACM" "$USB"; do
  [ -e "$p" ] || { echo "Port $p absent (ls /dev/ttyACM* /dev/ttyUSB*)"; exit 1; }
done
python3 - "$ACM" "$USB" <<'PY'
import serial, sys, time, os
acm, usb = sys.argv[1], sys.argv[2]
a = serial.Serial(acm, 115200, timeout=2)
u = serial.Serial(usb, int(__import__('os').environ.get('FA_VITESSE', '115200')), timeout=2)
time.sleep(0.5); a.reset_input_buffer(); u.reset_input_buffer()
def essai(nom, src, dst, msg):
    src.write(msg); src.flush()
    r = dst.read(len(msg)); ok = r == msg
    print(f"{nom:16}: {'OK' if ok else 'ÉCHEC'}  ({len(r)}/{len(msg)} octets)")
    return ok
ok1 = essai("adaptateur -> Pico", u, a, b"tour vers pico\n")
ok2 = essai("Pico -> adaptateur", a, u, b"pico vers tour\n")
if not (ok1 and ok2):
    print("Câblage à revoir : GP4 (broche 6) -> RXD, GP5 (broche 7) -> TXD, GND (broche 8) -> GND")
    sys.exit(1)
donnees = os.urandom(65536); recu = bytearray(); t0 = time.time()
for i in range(0, len(donnees), 1024):
    u.write(donnees[i:i+1024])
    while len(recu) < i + 1024 and time.time() - t0 < 30:
        recu += a.read(a.in_waiting or 1)
dt = time.time() - t0; ok3 = bytes(recu) == donnees
print(f"64 Ko           : {'OK' if ok3 else 'ÉCHEC'}  {len(recu)} octets en {dt:.1f} s = {len(recu)/dt/1024:.1f} Ko/s")
print("Liaison BONNE" if ok3 else "Pertes de données : vérifie la masse (GND)")
PY
