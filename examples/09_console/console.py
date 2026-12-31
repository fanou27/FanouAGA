#!/usr/bin/env python3
# FanouAGA - La Console de Fanou : fabrique les disques et les réglages de l'émulateur.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. by Fanou & Claude.
#
#   python3 examples/09_console/console.py \
#       --systeme ~/amiga/thea/thea1200_system.hdf --kickstart ~/amiga/thea/kick40068.A1200 \
#       --lha ~/amiga/jeux-whdload            (les jeux WHDLoad en .lha : TES jeux)
#       --dossiers ~/amiga/console/mes-dossiers   (des dossiers prêts, avec terrier.txt)
#       --amigastudio ~/amiga/trv/MeurtreAuLouvreAGA   (des projets AmigaStudio, compilés)
#       --jaquettes ~/amiga/console/jaquettes  (NomDuJeu.png : la jaquette, facultatif)
#       --sortie ~/amiga/console
#
# Ce qui sort, dans --sortie (rien de tout ça ne va sur GitHub : système, Kickstart et jeux sont
# à toi) :
#   Console-Systeme.hdf   une COPIE du disque système de ta THEA, avec SYS:Console/ (le carrousel)
#                         et, dans S:User-Startup, le lancement du carrousel avant le Workbench
#   Console-Jeux.hdf      le disque JEUX: : un dossier par jeu (terrier.txt, jaquette.fai, le jeu)
#   Console-A1200.fs-uae  FS-UAE : un A1200 comme la THEA (68020, 2 Mo chip, 4 Mo fast, carte RTG Zorro II :
#                         le système de la THEA la demande au démarrage)
#   Console-Muscle.fs-uae FS-UAE : 68040 JIT, 128 Mo, carte RTG (Workbench grand écran)
#   Console-A1200.uae     Amiberry, le conseillé (même machine ; il montre le pointeur sur le Workbench RTG)
#   Console-Muscle.uae    Amiberry, 68040 et 128 Mo
#   travail/jeux/         les dossiers des jeux, tels qu'ils sont mis sur Console-Jeux.hdf
#   rapport.txt           la liste des jeux, et ce qui n'a pas pu être ajouté
# On peut le relancer : tout est refait (le disque système repart de la copie de --systeme).
import argparse, hashlib, os, re, shutil, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont

ICI = os.path.dirname(os.path.abspath(__file__))
FA = os.path.normpath(os.path.join(ICI, "..", ".."))
JAQ = (192, 120)
rapport = []

def dit(*a):
    print(*a)
    rapport.append(" ".join(str(x) for x in a))

def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        sys.exit("ERREUR : %s\n%s%s" % (" ".join(cmd), r.stdout, r.stderr))
    return r.stdout

# --------------------------------------------------------------------- les jaquettes
def police(taille):
    for f in ("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, taille)
    try: return ImageFont.load_default(size=taille)
    except TypeError: return ImageFont.load_default()

def jaquette_carte(titre, png):
    """Pas d'image : une carte avec le titre, d'une couleur tirée du nom (toujours la même)."""
    h = hashlib.md5(titre.encode()).digest()
    c1 = (40 + h[0] % 120, 30 + h[1] % 100, 60 + h[2] % 140)
    c2 = (c1[0] // 4, c1[1] // 4, c1[2] // 3)
    im = Image.new("RGB", JAQ)
    d = ImageDraw.Draw(im)
    for y in range(JAQ[1]):
        t = y / JAQ[1]
        d.line([(0, y), (JAQ[0], y)], fill=tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(3)))
    d.rectangle((3, 3, JAQ[0] - 4, JAQ[1] - 4), outline=(240, 200, 120))
    mots, lignes, cur = titre.split(), [], ""
    f = police(20)
    for m in mots:                                  # le titre sur 3 lignes au plus
        essai = (cur + " " + m).strip()
        if d.textlength(essai, font=f) > JAQ[0] - 20 and cur:
            lignes.append(cur); cur = m
        else: cur = essai
    lignes.append(cur)
    lignes = lignes[:3]
    y = (JAQ[1] - len(lignes) * 24) // 2
    for l in lignes:
        w = d.textlength(l, font=f)
        d.text(((JAQ[0] - w) / 2 + 1, y + 1), l, font=f, fill=(0, 0, 0))
        d.text(((JAQ[0] - w) / 2, y), l, font=f, fill=(255, 236, 190))
        y += 24
    im.save(png)

def jaquette_image(src, png):
    """Une image : remplie à 192 x 120 (coupée au milieu si elle n'a pas les mêmes proportions)."""
    im = Image.open(src).convert("RGB")
    r = max(JAQ[0] / im.width, JAQ[1] / im.height)
    im = im.resize((max(JAQ[0], round(im.width * r)), max(JAQ[1], round(im.height * r))), Image.LANCZOS)
    x, y = (im.width - JAQ[0]) // 2, (im.height - JAQ[1]) // 2
    im.crop((x, y, x + JAQ[0], y + JAQ[1])).save(png)

def faire_jaquette(dossier, titre, sources):
    png = os.path.join(dossier, "jaquette.png")
    for s in sources:
        if s and os.path.isfile(s):
            jaquette_image(s, png); break
    else:
        jaquette_carte(titre, png)
    run([sys.executable, "-W", "ignore", os.path.join(FA, "tools", "fa_conv.py"), png,
         "-o", os.path.join(dossier, "jaquette.fai"), "--couleurs", "128"])
    os.remove(png)

def chercher_jaquette(rep, *noms):
    if not rep: return None
    for n in noms:
        for ext in (".png", ".jpg", ".jpeg"):
            for v in (n, n.lower(), n.replace(" ", "")):
                p = os.path.join(rep, v + ext)
                if os.path.isfile(p): return p
    return None

def jaquette_workbench(png):
    """le Workbench 3.1, façon années 90 : la barre de titre, deux fenêtres, des icônes"""
    im = Image.new("RGB", JAQ, (149, 149, 149))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, JAQ[0], 10), fill=(255, 255, 255)); d.line((0, 10, JAQ[0], 10), fill=(0, 0, 0))
    d.text((4, 0), "Workbench 3.1", font=police(9), fill=(0, 0, 0))
    for x0, y0, x1, y1, t in ((14, 22, 120, 92, "Jeux"), (70, 44, 182, 112, "System")):
        d.rectangle((x0, y0, x1, y1), fill=(170, 170, 170), outline=(0, 0, 0))
        d.rectangle((x0, y0, x1, y0 + 9), fill=(102, 136, 187)); d.text((x0 + 4, y0 - 1), t, font=police(9), fill=(255, 255, 255))
        for i in range(3):
            ix = x0 + 10 + i * 32
            if ix + 18 < x1:
                d.rectangle((ix, y0 + 18, ix + 18, y0 + 30), fill=(255, 255, 255), outline=(0, 0, 0))
                d.rectangle((ix + 3, y0 + 21, ix + 15, y0 + 24), fill=(102, 136, 187))
    im.save(png)

def jaquette_redemarrer(png):
    im = Image.new("RGB", JAQ, (24, 18, 44))
    d = ImageDraw.Draw(im)
    cx, cy, r = JAQ[0] // 2, JAQ[1] // 2 - 6, 30
    d.arc((cx - r, cy - r, cx + r, cy + r), 300, 240, fill=(240, 138, 36), width=7)
    d.line((cx, cy - r - 4, cx, cy - 4), fill=(240, 138, 36), width=7)
    f = police(13); t = "Redémarrer"
    d.text(((JAQ[0] - d.textlength(t, font=f)) / 2, JAQ[1] - 24), t, font=f, fill=(255, 216, 96))
    im.save(png)

def entree_systeme(dossier, titre, court, action, ordre, lignes, dessin):
    os.makedirs(dossier, exist_ok=True)
    with open(os.path.join(dossier, "terrier.txt"), "w", encoding="utf-8") as f:
        f.write("titre=%s\ncourt=%s\nrubrique=Système\naction=%s\nordre=%d\n" % (titre, court, action, ordre))
        for l in lignes: f.write("ligne=%s\n" % l)
    png = os.path.join(dossier, "jaquette.png")
    dessin(png)
    run([sys.executable, "-W", "ignore", os.path.join(FA, "tools", "fa_conv.py"), png,
         "-o", os.path.join(dossier, "jaquette.fai"), "--couleurs", "128"])
    os.remove(png)

# --------------------------------------------------------------------- terrier.txt
def ecrire_terrier(dossier, titre, rubrique, lancer, lignes=(), plus=()):
    with open(os.path.join(dossier, "terrier.txt"), "w", encoding="utf-8") as f:
        f.write("titre=%s\nrubrique=%s\n" % (titre, rubrique))
        for l in list(lignes)[:3]: f.write("ligne=%s\n" % l)
        f.write("lancer=%s\n" % lancer)
        for p in plus: f.write(p + "\n")

def titre_lisible(nom):
    """PinballFantasies -> Pinball Fantasies, Lotus3 -> Lotus 3, Turrican_II -> Turrican II"""
    t = nom.replace("_", " ").replace("-", " ")
    t = re.sub(r"(?<=[a-z])(?=[A-Z0-9])", " ", t)
    t = re.sub(r"(?<=[0-9])(?=[A-Za-z])", " ", t)
    return re.sub(r"\s+", " ", t).strip()

def nom_amiga(t):
    """un nom de dossier sûr pour l'Amiga (30 caractères, sans : / ni accents)"""
    t = re.sub(r"[^A-Za-z0-9 _.\-]", "", t.encode("ascii", "ignore").decode())
    return (t.strip() or "Jeu")[:30]

# --------------------------------------------------------------------- les sources de jeux
def jeux_lha(rep, dest, jaq):
    for f in sorted(os.listdir(rep)):
        if not f.lower().endswith(".lha"): continue
        tmp = tempfile.mkdtemp()
        r = subprocess.run(["lha", "xqw=" + tmp, os.path.join(rep, f)], capture_output=True)
        hauts = [d for d in os.listdir(tmp) if os.path.isdir(os.path.join(tmp, d))]
        if r.returncode or len(hauts) != 1:
            dit("  PAS AJOUTÉ (archive inattendue) :", f); shutil.rmtree(tmp); continue
        haut = os.path.join(tmp, hauts[0])
        slaves = [s for s in os.listdir(haut) if s.lower().endswith(".slave")]
        if not slaves:
            dit("  PAS AJOUTÉ (pas de .slave, ce n'est pas un jeu WHDLoad) :", f); shutil.rmtree(tmp); continue
        titre = titre_lisible(hauts[0])
        d = os.path.join(dest, nom_amiga(hauts[0]))
        if os.path.exists(d): shutil.rmtree(d)
        shutil.move(haut, d)
        shutil.rmtree(tmp)
        marques = [m for m in ("AGA", "CD32", "ECS", "OCS") if re.search(r"(^|[_\-\s(])%s($|[_\-\s.)])" % m, f, re.I)]
        lignes = ["Jeu WHDLoad" + (" - " + " ".join(marques) if marques else ""), "F10 : revenir à la Console"]
        # propre=oui : WHDLoad démarre sur un Amiga tout neuf (redémarrage avant), comme sur la THEA
        ecrire_terrier(d, titre, "Jeux", "WHDLoad %s PRELOAD QUITKEY=89" % slaves[0], lignes, ["propre=oui"])
        faire_jaquette(d, titre, [chercher_jaquette(jaq, hauts[0], titre, os.path.splitext(f)[0])])
        dit("  Jeux      :", titre)

def jeux_dossiers(rep, dest, jaq):
    for n in sorted(os.listdir(rep)):
        src = os.path.join(rep, n)
        if not os.path.isfile(os.path.join(src, "terrier.txt")): continue
        d = os.path.join(dest, nom_amiga(n))
        if os.path.exists(d): shutil.rmtree(d)
        shutil.copytree(src, d)
        cles = {}
        for l in open(os.path.join(d, "terrier.txt"), encoding="utf-8", errors="replace"):
            if "=" in l: cles.setdefault(l.split("=", 1)[0], l.split("=", 1)[1].strip())
        if "rubrique" not in cles:
            with open(os.path.join(d, "terrier.txt"), "a", encoding="utf-8") as f: f.write("rubrique=Mes jeux\n")
        titre = cles.get("titre", n)
        if not os.path.isfile(os.path.join(d, "jaquette.fai")):
            faire_jaquette(d, titre, [chercher_jaquette(jaq, n, titre), os.path.join(d, "jaquette.png"),
                                      os.path.join(d, "vignette.png")])
        for f in ("vignette.png", "jaquette.png"):
            if os.path.exists(os.path.join(d, f)): os.remove(os.path.join(d, f))
        dit("  %-9s :" % cles.get("rubrique", "Mes jeux"), titre)

def jeux_amigastudio(projet, dest, jaq):
    ams = {}
    for l in open(os.path.join(projet, "projet.ams"), encoding="utf-8", errors="replace"):
        if "=" in l and not l.startswith("#"): k, v = l.split("=", 1); ams[k.strip()] = v.strip()
    hd = os.path.join(projet, "build", "hd")
    exe = ams.get("executable", "")
    if not os.path.isfile(os.path.join(hd, exe)):
        dit("  PAS AJOUTÉ (pas compilé : amigastudio.sh build %s) :" % projet, ams.get("nom", projet)); return
    titre = ams.get("nom", os.path.basename(projet))
    d = os.path.join(dest, nom_amiga(titre))
    if os.path.exists(d): shutil.rmtree(d)
    shutil.copytree(hd, d, ignore=shutil.ignore_patterns("pilote.txt", "scores.txt"))   # jamais le pilote automatique
    plus = ["propre=oui"] if ams.get("cible", "A1200") == "A1200" else []
    ecrire_terrier(d, titre, "Mes jeux", exe, ["Fait avec AmigaStudio", "by Fanou & Claude"], plus)
    images = os.path.join(projet, "assets", "images")
    faire_jaquette(d, titre, [chercher_jaquette(jaq, os.path.basename(projet), titre),
                              os.path.join(images, "titre.png"), os.path.join(images, "jaquette.png")])
    dit("  Mes jeux  :", titre)

# --------------------------------------------------------------------- les disques
BLOC_DEBUT, BLOC_FIN = ";BEGIN Console de Fanou", ";END Console de Fanou"
BLOC = BLOC_DEBUT + """ (le carrousel, avant le Workbench : FanouAGA examples/09_console)
If EXISTS SYS:Console/carrousel
  CD SYS:Console
  SYS:Console/carrousel >NIL:
  CD SYS:
EndIf
""" + BLOC_FIN + "\n"

def ecran_natif(hdf, travail):
    """Le Workbench de la Console en PAL haute résolution entrelacée (AGA), au lieu de la carte RTG : dans FS-UAE
    le pointeur de la souris reste invisible sur l'écran RTG. On change seulement screenmode.prefs de la COPIE."""
    sm = os.path.join(travail, "screenmode.prefs")
    r = subprocess.run(["xdftool", hdf, "read", "Prefs/Env-Archive/Sys/screenmode.prefs", sm], capture_output=True)
    if r.returncode or not os.path.isfile(sm):
        dit("  (pas de screenmode.prefs : le Workbench garde son écran)"); return []
    b = bytearray(open(sm, "rb").read())
    i = b.find(b"SCRM")
    if i < 0 or len(b) < i + 8 + 28: return []
    d = i + 8 + 16                                     # après les 16 octets réservés
    b[d:d + 4] = (0x00029004).to_bytes(4, "big")       # PAL:HighRes Laced (640 x 512)
    b[d + 8:d + 10] = (4).to_bytes(2, "big")           # 16 couleurs
    open(sm, "wb").write(b)
    dit("  Workbench en PAL haute résolution entrelacée (pointeur visible dans FS-UAE)")
    return ["+", "delete", "Prefs/Env-Archive/Sys/screenmode.prefs", "+", "write", sm, "Prefs/Env-Archive/Sys/screenmode.prefs"]

def icone_outil(png_coyote, sortie_info, apercu=None):
    """Une icône Workbench 2/3 (WBTOOL, 4 couleurs : gris, noir, blanc, bleu) avec le coyote de Fanou.
    Format DiskObject classique : 78 octets, puis la structure Image (20) et ses 2 plans de bits."""
    import struct
    L, H = 48, 26
    im = Image.new("P", (L, H), 0)
    coy = Image.open(png_coyote).convert("RGBA")
    coy.thumbnail((L - 4, H - 2), Image.LANCZOS)
    ox, oy = (L - coy.width) // 2, (H - coy.height) // 2
    px = im.load()
    for y in range(coy.height):
        for x in range(coy.width):
            r, g, b, a = coy.getpixel((x, y))
            if a < 100: continue
            v = (r * 3 + g * 6 + b) // 10
            px[ox + x, oy + y] = 1 if v < 80 else (2 if v > 190 else 3)
    if apercu:
        a = im.copy(); a.putpalette([149, 149, 149, 0, 0, 0, 255, 255, 255, 59, 103, 162] + [0] * 756)
        a.convert("RGB").resize((L * 4, H * 4), Image.NEAREST).save(apercu)
    mots = (L + 15) // 16
    plans = b""
    for p in range(2):
        for y in range(H):
            for m in range(mots):
                w = 0
                for bit in range(16):
                    x = m * 16 + bit
                    if x < L and (px[x, y] >> p) & 1: w |= 0x8000 >> bit
                plans += struct.pack(">H", w)
    gadget = struct.pack(">IhhHHHHHIIIIIHI", 0, 0, 0, L, H + 1, 0x0004, 0x0003, 0x0001, 1, 0, 0, 0, 0, 0, 1)
    diskobj = struct.pack(">HH", 0xE310, 1) + gadget + struct.pack(">BBIIiiIII", 3, 0, 0, 0,
                                                                   -0x80000000, -0x80000000, 0, 0, 4096)
    image = struct.pack(">hhHHHIBBI", 0, 0, L, H, 2, 1, 3, 0, 0)
    assert len(diskobj) == 78 and len(image) == 20
    open(sortie_info, "wb").write(diskobj + image + plans)

def disque_systeme(src, hdf, travail, whdload, kicks, wb_natif=False):
    dit("Disque système :", hdf, "(copie de %s)" % src)
    shutil.copyfile(src, hdf)
    c = os.path.join(travail, "console")
    os.makedirs(c, exist_ok=True)
    shutil.copy(os.path.join(FA, "build", "09_console", "carrousel"), c)
    shutil.copy(os.path.join(FA, "data", "police.faf"), c)
    run([sys.executable, os.path.join(ICI, "fond.py"), os.path.join(travail, "fond.png")])
    run([sys.executable, "-W", "ignore", os.path.join(FA, "tools", "fa_conv.py"), os.path.join(travail, "fond.png"),
         "-o", os.path.join(c, "fond.fai"), "--couleurs", "112"])
    mod = os.path.join(FA, "data", "demo.mod")
    if os.path.isfile(mod): shutil.copy(mod, os.path.join(c, "musique.mod"))
    os.makedirs(os.path.join(c, "Jeux"), exist_ok=True)
    entree_systeme(os.path.join(c, "Jeux", "Workbench"), "Workbench", "Bureau", "workbench", 1,
                   ["Le bureau de l'Amiga", "(Shell, outils, réglages)", "Retour : Redémarrer"], jaquette_workbench)
    entree_systeme(os.path.join(c, "Jeux", "Redemarrer"), "Redémarrer", "Relancer", "redemarrer", 2,
                   ["Repartir de zéro :", "la Console revient"], jaquette_redemarrer)
    us = os.path.join(travail, "User-Startup")
    subprocess.run(["xdftool", hdf, "read", "S/User-Startup", us], capture_output=True)
    t = open(us, encoding="latin-1").read() if os.path.exists(us) else ""
    t = re.sub(re.escape(BLOC_DEBUT) + r".*?" + re.escape(BLOC_FIN) + r"\n?", "", t, flags=re.S)
    with open(us, "w", encoding="latin-1") as f: f.write(t.rstrip("\n") + "\n\n" + BLOC)
    cmd = ["xdftool", hdf, "delete", "Console", "all"]
    subprocess.run(cmd, capture_output=True)
    cmd = ["xdftool", hdf, "write", c, "Console", "+", "delete", "S/User-Startup", "+", "write", us, "S/User-Startup"]
    if whdload and os.path.isfile(whdload):
        cmd += ["+", "write", whdload, "C/WHDLoad"]
        dit("  WHDLoad dans C:")
    else:
        dit("  ATTENTION : WHDLoad absent (%s) : les jeux .lha ne pourront pas démarrer" % whdload)
    if kicks and os.path.isdir(kicks):
        subprocess.run(["xdftool", hdf, "makedir", "Devs/Kickstarts"], capture_output=True)
        for k in sorted(os.listdir(kicks)):
            cmd += ["+", "write", os.path.join(kicks, k), "Devs/Kickstarts/" + k]
        dit("  Kickstarts pour WHDLoad dans DEVS:Kickstarts")
    # « La Console » sur le bureau du Workbench : elle redémarre l'Amiga, et le carrousel revient
    retour = os.path.join(FA, "build", "09_console", "retour")
    if os.path.isfile(retour):
        info = os.path.join(travail, "La Console.info")
        icone_outil(os.path.join(ICI, "..", "06_terrier", "coyote.png"), info)
        bd = os.path.join(travail, "backdrop")
        r = subprocess.run(["xdftool", hdf, "read", ".backdrop", bd], capture_output=True)
        lignes = [l for l in (open(bd, "rb").read().split(b"\n") if r.returncode == 0 and os.path.isfile(bd) else []) if l.strip()]
        if b":La Console" not in lignes: lignes.append(b":La Console")
        open(bd, "wb").write(b"\n".join(lignes) + b"\n")
        for n in ("La Console", "La Console.info", ".backdrop"):
            subprocess.run(["xdftool", hdf, "delete", n], capture_output=True)
        cmd += ["+", "write", retour, "La Console", "+", "write", info, "La Console.info", "+", "write", bd, ".backdrop"]
        dit("  Icône « La Console » sur le bureau du Workbench (retour au carrousel)")
    if wb_natif: cmd += ecran_natif(hdf, travail)
    run(cmd)

def disque_jeux(dest, hdf):
    taille = 0
    for r, _, fs in os.walk(dest):
        for f in fs: taille += os.path.getsize(os.path.join(r, f)) + 1024
    mo = max(64, int(taille * 1.3 / 1048576) + 32)
    dit("Disque des jeux : %s (%d Mo)" % (hdf, mo))
    if os.path.exists(hdf): os.remove(hdf)
    run(["rdbtool", hdf, "create", "size=%dM" % mo, "+", "init", "+", "add", "size=100%", "name=DH1",
         "dostype=0x444f5301", "bootable=0"])
    run(["xdftool", hdf, "open", "part=DH1", "+", "format", "Jeux", "ffs"])
    for n in sorted(os.listdir(dest)):
        run(["xdftool", hdf, "write", os.path.join(dest, n), n])

def reglages(sortie, kick):
    s = os.path.abspath(sortie)
    commun = ("kickstart_file = %s\nhard_drive_0 = %s/Console-Systeme.hdf\nhard_drive_1 = %s/Console-Jeux.hdf\n"
              "joystick_port_1 = auto\njoystick_port_0 = mouse\nfloppy_drive_volume = 0\n"
              "# le pointeur dessiné par l'Amiga (Picasso96) : sinon il est invisible sur le Workbench RTG\n"
              "uae_gfxcard_hardware_sprite = false\n" % (kick, s, s))
    open(os.path.join(s, "Console-A1200.fs-uae"), "w").write(
        "# La Console de Fanou : un A1200 comme la THEA1200 (68020, 2 Mo chip, 4 Mo fast, carte RTG uaegfx comme la THEA :\n"
        "# son système la cherche au démarrage). by Fanou & Claude\n"
        "[fs-uae]\namiga_model = A1200\nfast_memory = 4096\ngraphics_card = uaegfx-z2\n" + commun)
    open(os.path.join(s, "Console-Muscle.fs-uae"), "w").write(
        "# La Console de Fanou, version musclée : 68040 avec JIT, 128 Mo de Zorro III, carte RTG pour le Workbench.\n"
        "# Les jeux AGA tournent aussi, mais certains vieux jeux préfèrent Console-A1200.\n"
        "[fs-uae]\namiga_model = A1200\ncpu = 68040\nfpu = 68040\njit_compiler = 1\nzorro_iii_memory = 131072\n"
        "graphics_card = uaegfx\n" + commun)
    # Amiberry (l'émulateur de la THEA) : il montre le pointeur sur le Workbench RTG. Mêmes clés que WinUAE :
    # chipmem_size en 512 Ko, fastmem_size / z3mem_size / gfxcard_size en Mo ; hardfile2 0,0,0 = disque RDB.
    disques = ("hardfile2=rw,DH0:%s/Console-Systeme.hdf,0,0,0,512,0,,uae0\n"
               "hardfile2=rw,DH1:%s/Console-Jeux.hdf,0,0,0,512,-128,,uae1\n" % (s, s))
    open(os.path.join(s, "Console-A1200.uae"), "w").write(
        "; La Console de Fanou pour Amiberry : un A1200 comme la THEA1200. by Fanou & Claude\n"
        "config_description=La Console de Fanou (A1200)\nchipset=aga\nchipset_compatible=A1200\n"
        "cpu_type=68ec020\ncpu_model=68020\ncpu_speed=real\n"
        "chipmem_size=4\nfastmem_size=4\ngfxcard_type=ZorroII\ngfxcard_size=4\nkickstart_rom_file=%s\n" % kick + disques)
    open(os.path.join(s, "Console-Muscle.uae"), "w").write(
        "; La Console de Fanou pour Amiberry, version musclée : 68040, 128 Mo de Zorro III, carte RTG Zorro III.\n"
        "config_description=La Console de Fanou (68040)\nchipset=aga\nchipset_compatible=A1200\n"
        "cpu_type=68040\ncpu_model=68040\nfpu_model=68040\ncpu_speed=max\ncpu_compatible=false\naddress_space_24=false\n"
        "chipmem_size=4\nz3mem_size=128\ngfxcard_type=ZorroIII\ngfxcard_size=32\nkickstart_rom_file=%s\n" % kick + disques)
    dit("Réglages : Console-A1200.uae et Console-Muscle.uae (Amiberry), Console-A1200.fs-uae et Console-Muscle.fs-uae")

def main():
    a = argparse.ArgumentParser(description="La Console de Fanou : les disques pour l'émulateur")
    a.add_argument("--systeme", required=True, help="le disque système de ta THEA (thea1200_system.hdf)")
    a.add_argument("--kickstart", required=True)
    a.add_argument("--lha", action="append", default=[], help="un dossier de jeux WHDLoad .lha")
    a.add_argument("--dossiers", action="append", default=[], help="un dossier de dossiers prêts (terrier.txt)")
    a.add_argument("--amigastudio", action="append", default=[], help="un projet AmigaStudio compilé")
    a.add_argument("--jaquettes", help="des images NomDuJeu.png")
    a.add_argument("--whdload", default=os.path.join(ICI, "..", "06_terrier", "local", "C", "WHDLoad"))
    a.add_argument("--kickstarts", default=os.path.join(ICI, "..", "06_terrier", "local", "Devs", "Kickstarts"))
    a.add_argument("--sortie", required=True)
    a.add_argument("--wb-natif", action="store_true",
                   help="Workbench en PAL haute résolution entrelacée (FS-UAE ne montre pas le pointeur sur l'écran RTG)")
    o = a.parse_args()
    if not os.path.isfile(os.path.join(FA, "build", "09_console", "carrousel")):
        sys.exit("Compile d'abord le carrousel : make build/09_console/carrousel")
    for p in ("xdftool", "rdbtool", "lha"):
        if not shutil.which(p): sys.exit("Il manque %s (amitools : pip install amitools ; lha : sudo apt install lhasa)" % p)
    for f, quoi in ((o.systeme, "le disque système de ta THEA"), (o.kickstart, "le Kickstart")):
        if not os.path.isfile(f):
            sys.exit("Il manque %s : %s\n  Sur ce PC, fais d'abord : bash tools/installer-thea.sh /media/fanou/CLE"
                     "  (la clé Workbench de la THEA,\n  ou sa sauvegarde A1200_tar.gz), ou copie ~/amiga/thea depuis la tour." % (quoi, f))
    os.makedirs(o.sortie, exist_ok=True)
    travail = os.path.join(o.sortie, "travail")
    jeux = os.path.join(travail, "jeux")
    if os.path.isdir(jeux): shutil.rmtree(jeux)
    os.makedirs(jeux)
    dit("Les jeux :")
    def present(chemin, quoi):                   # un dossier absent : on le dit et on continue
        if os.path.isdir(chemin): return True
        dit("  PAS TROUVÉ (%s) : %s - ignoré" % (quoi, chemin)); return False
    for r in o.lha:
        if present(r, "jeux .lha"): jeux_lha(r, jeux, o.jaquettes)
    for r in o.dossiers:
        if present(r, "dossiers"): jeux_dossiers(r, jeux, o.jaquettes)
    for p in o.amigastudio:
        if present(p, "projet AmigaStudio"): jeux_amigastudio(p, jeux, o.jaquettes)
    if o.jaquettes and not os.path.isdir(o.jaquettes):
        dit("  PAS TROUVÉ (jaquettes) : %s - cartes au nom des jeux" % o.jaquettes); o.jaquettes = None
    disque_systeme(o.systeme, os.path.join(o.sortie, "Console-Systeme.hdf"), travail, o.whdload, o.kickstarts, o.wb_natif)
    disque_jeux(jeux, os.path.join(o.sortie, "Console-Jeux.hdf"))
    reglages(o.sortie, os.path.abspath(o.kickstart))
    open(os.path.join(o.sortie, "rapport.txt"), "w", encoding="utf-8").write("\n".join(rapport) + "\n")
    print("\nPrêt. Lance : make console-amiberry   (ou : flatpak run com.blitterstudio.amiberry --config %s -G)"
          % os.path.join(os.path.abspath(o.sortie), "Console-A1200.uae"))

if __name__ == "__main__":
    main()
