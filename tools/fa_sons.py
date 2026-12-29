#!/usr/bin/env python3
"""fa_sons - banque de bruitages FanouAGA (.fsb) pour fa_sons_load() / fa_son_play().

(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

En ligne de commande, à partir de fichiers WAV (mono ou stéréo, 8 ou 16 bits, toute fréquence) :

    python3 tools/fa_sons.py data/sons.fsb pas.wav prend.wav porte.wav:40
                                  (« :40 » : volume 0..64 de ce son, 64 par défaut)

Depuis Python (sons calculés) : ecrire_banque(chemin, [(donnees, taux, volume), ...]).
Format : "FASB", nombre (mot), puis pour chaque son : période Paula (mot), volume (mot),
longueur en octets (long, paire), données 8 bits signées commençant par deux octets nuls.
"""
import struct
import sys
import wave

from fa_mod import en_8bits, periode_pour


def rogner(donnees, seuil=0.006):
    """Coupe la fin silencieuse (queue de réverbération inaudible en 8 bits) : de la chip en moins."""
    m = max(1e-9, max(abs(float(v)) for v in donnees))
    fin = len(donnees)
    while fin > 2 and abs(float(donnees[fin - 1])) < seuil * m:
        fin -= 1
    return list(donnees[:fin + 1])


def ecrire_banque(chemin, sons, rogne=True):
    b = bytearray(b"FASB" + struct.pack(">H", len(sons)))
    for donnees, taux, volume in sons:
        octets = en_8bits(rogner(donnees) if rogne else donnees)
        if len(octets) > 131070:
            octets = octets[:131070]
        b += struct.pack(">HHI", periode_pour(taux), volume, len(octets)) + octets
    with open(chemin, "wb") as f:
        f.write(b)
    return len(b)


def lire_wav(nom):
    w = wave.open(nom, "rb")
    n, canaux, larg, taux = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
    brut = w.readframes(n)
    vals = []
    for i in range(n):
        acc = 0.0
        for c in range(canaux):
            o = (i * canaux + c) * larg
            if larg == 1:
                acc += (brut[o] - 128) / 128.0
            else:
                acc += struct.unpack_from("<h", brut, o)[0] / 32768.0
        vals.append(acc / canaux)
    # au-delà de 22 kHz, Paula ne suit pas : on garde un échantillon sur deux
    while taux > 28000:
        vals, taux = vals[::2], taux // 2
    return vals, taux


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sons = []
    for arg in sys.argv[2:]:
        nom, _, vol = arg.partition(":")
        donnees, taux = lire_wav(nom)
        sons.append((donnees, taux, int(vol) if vol else 64))
        print(f"  {nom} : {len(donnees)} échantillons à {taux} Hz")
    print(f"{sys.argv[1]} : {ecrire_banque(sys.argv[1], sons)} octets")
