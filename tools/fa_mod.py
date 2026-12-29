#!/usr/bin/env python3
"""fa_mod - écrire un module ProTracker (.mod, 4 voies, « M.K. ») depuis Python.

(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

Utilisation (voir tools/demo_son.py et, dans le jeu, tools/musique.py) :

    from fa_mod import Module, Sample, periode, note
    m = Module("ma musique")
    oud = m.sample(Sample("oud", donnees_float, volume=64))        # numéro 1..31
    p = m.pattern()                                               # 64 lignes x 4 voies
    p.set(0, 0, note("D-2"), oud, 0xC, 40)                        # ligne, voie, note, sample, effet, param
    m.order = [0, 0]
    m.write("data/musique.mod")

Les échantillons sont des listes (ou tableaux numpy) de nombres entre -1 et 1, convertis en 8 bits
signés. Un sample non bouclé commence par deux octets nuls (convention ProTracker / ptplayer).
Un sample bouclé : loop_start et loop_len en octets (pairs).

Hauteurs : la note « C-2 » (période 428) joue le sample à 8 287 Hz (horloge PAL 3 546 895 / 428).
Un sample enregistré à 8 287 échantillons par seconde sonne donc à sa hauteur d'origine sur C-2.
"""
import struct

PAL = 3546895
NOMS = ["C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"]
PERIODES = [856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
            428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
            214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113]
TAUX_C2 = PAL / 428          # 8287 Hz : la note C-2 joue le sample à cette fréquence


def note(nom):
    """« C-1 » .. « B-3 » -> période ProTracker (0 = pas de note)."""
    if not nom or nom in ("---", "..."):
        return 0
    i = NOMS.index(nom[:2])
    octave = int(nom[2])
    return PERIODES[(octave - 1) * 12 + i]


def periode(index):
    """Index 0..35 (C-1 = 0, B-3 = 35) -> période."""
    return PERIODES[index]


def periode_pour(taux):
    """Période Paula qui joue un son échantillonné à `taux` Hz à sa hauteur d'origine."""
    return max(113, int(round(PAL / taux)))


def en_8bits(donnees, crete=0.95, silence_debut=True):
    """Liste de -1..1 -> bytes 8 bits signés, longueur paire ; normalisés à la crête donnée."""
    m = max(1e-9, max(abs(float(v)) for v in donnees))
    k = 127 * crete / m
    octets = bytearray((int(round(float(v) * k)) & 0xFF) for v in donnees)
    if silence_debut:
        octets[0:2] = b"\0\0"
    if len(octets) & 1:
        octets.append(0)
    return bytes(octets)


class Sample:
    def __init__(self, nom, donnees, volume=64, loop_start=0, loop_len=0, crete=0.95, finetune=0):
        self.nom = nom[:22]
        self.octets = en_8bits(donnees, crete, silence_debut=(loop_len == 0))
        if len(self.octets) > 131070:
            raise ValueError(f"sample {nom} trop long ({len(self.octets)} octets, 128 Ko max)")
        self.volume = volume
        self.finetune = finetune & 15
        self.loop_start = loop_start & ~1
        self.loop_len = loop_len & ~1


class Pattern:
    def __init__(self):
        self.cases = [[(0, 0, 0, 0) for _ in range(4)] for _ in range(64)]

    def set(self, ligne, voie, periode=0, sample=0, effet=0, param=0):
        self.cases[ligne][voie] = (periode, sample, effet, param)

    def get(self, ligne, voie):
        return self.cases[ligne][voie]

    def effet(self, ligne, voie, effet, param):
        """Ajoute un effet à une case sans toucher à la note."""
        p, s, _, _ = self.cases[ligne][voie]
        self.cases[ligne][voie] = (p, s, effet, param)

    def octets(self):
        b = bytearray()
        for ligne in self.cases:
            for (per, smp, eff, par) in ligne:
                b += bytes([(smp & 0xF0) | ((per >> 8) & 0x0F), per & 0xFF,
                            ((smp & 0x0F) << 4) | (eff & 0x0F), par & 0xFF])
        return bytes(b)


class Module:
    def __init__(self, titre):
        self.titre = titre[:20]
        self.samples = []
        self.patterns = []
        self.order = []

    def sample(self, s):
        if len(self.samples) >= 31:
            raise ValueError("31 samples au plus")
        self.samples.append(s)
        return len(self.samples)          # numéro ProTracker 1..31

    def pattern(self):
        self.patterns.append(Pattern())
        return self.patterns[-1]

    def octets(self):
        b = bytearray(self.titre.encode("latin-1").ljust(20, b"\0"))
        for i in range(31):
            if i < len(self.samples):
                s = self.samples[i]
                lg = len(s.octets) // 2
                ls, ll = s.loop_start // 2, (s.loop_len // 2) if s.loop_len else 1
                b += s.nom.encode("latin-1").ljust(22, b"\0")
                b += struct.pack(">HBBHH", lg, s.finetune, s.volume, ls, ll)
            else:
                b += b"\0" * 22 + struct.pack(">HBBHH", 0, 0, 0, 0, 1)
        b += bytes([len(self.order), 127])
        b += bytes(self.order + [0] * (128 - len(self.order)))
        b += b"M.K."
        for p in self.patterns:
            b += p.octets()
        for s in self.samples:
            b += s.octets
        return bytes(b)

    def write(self, chemin):
        d = self.octets()
        with open(chemin, "wb") as f:
            f.write(d)
        return len(d)
