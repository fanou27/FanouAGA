#!/usr/bin/env python3
"""fa_serie_tour - côté tour du test série FanouAGA.
Affiche tout ce qui arrive de la THEA1200 et envoie « ici la tour #n » toutes les 10 s.
Ctrl-C pour arrêter.   Usage : python3 fa_serie_tour.py [port] [bauds]"""
import sys, time
try:
    import serial
except ImportError:
    sys.exit("il faut pyserial : sudo apt install python3-serial")

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
bauds = int(sys.argv[2]) if len(sys.argv) > 2 else int(__import__("os").environ.get("FA_VITESSE", "115200"))
u = serial.Serial(port, bauds, timeout=0.1)
print(f"fa_serie_tour : {port} à {bauds} bauds. Ctrl-C pour arrêter.\n")
n = recus = 0
prochain = time.time()
ligne = b""
try:
    while True:
        d = u.read(256)
        if d:
            recus += len(d)
            ligne += d
            while b"\n" in ligne:
                l, ligne = ligne.split(b"\n", 1)
                print(time.strftime("%H:%M:%S"), "<-", l.rstrip(b"\r").decode("latin-1"))
        if time.time() >= prochain:
            n += 1
            u.write(f"ici la tour #{n}\r\n".encode())
            print(time.strftime("%H:%M:%S"), f"-> ici la tour #{n}   (reçus jusqu'ici : {recus} octets)")
            prochain += 10
except KeyboardInterrupt:
    print(f"\nArrêt. {n} messages envoyés, {recus} octets reçus.")
