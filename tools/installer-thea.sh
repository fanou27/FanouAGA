#!/usr/bin/env bash
# =====================================================================================
#  FanouAGA - installer-thea.sh : le profil FS-UAE « THEA1200 » sur la tour.
#  (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#  Reproduit dans FS-UAE la THEA1200 de l'utilisateur : même Kickstart 3.1 (40.68),
#  même Workbench (disques System et Work de la clé), carte RTG uaegfx comme sur la
#  vraie machine, et le dossier de travail de la tour monté en DEV:.
#
#  Usage :   bash tools/installer-thea.sh  /chemin/A1200_tar.gz     (sauvegarde de la clé)
#       ou   bash tools/installer-thea.sh  /media/fanou/CLE         (la clé elle-même)
#
#  Les fichiers de la clé ne sont jamais modifiés : on travaille sur des COPIES dans
#  ~/amiga/thea (ROM et Workbench sont sous licence : ce dossier ne va pas sur GitHub).
#  On peut relancer le script : il refait tout à neuf (les disques copiés sont remplacés).
#
#  Variables : THEA (~/amiga/thea), TRV (~/amiga/trv, monté en DEV:)
# =====================================================================================
if [ -z "${BASH_VERSION:-}" ]; then exec bash "$0" "$@"; fi
set -euo pipefail

THEA="${THEA:-$HOME/amiga/thea}"
TRV="${TRV:-$HOME/amiga/trv}"
SOURCE="${1:-}"

rouge() { printf '\033[1;31m%s\033[0m\n' "$*" >&2; }
vert()  { printf '\033[1;32m%s\033[0m\n' "$*"; }
etape() { printf '\n\033[1;34m== %s\033[0m\n' "$*"; }
stop()  { rouge "ARRÊT : $1"; shift; for l in "$@"; do echo "   $l" >&2; done; exit 1; }

[ -n "$SOURCE" ] || stop "donnez la sauvegarde de la clé (A1200_tar.gz) ou le dossier de la clé." \
    "bash tools/installer-thea.sh ~/Téléchargements/A1200_tar.gz"
command -v python3 >/dev/null || stop "python3 manque." "sudo apt install python3"
command -v fs-uae  >/dev/null || stop "FS-UAE manque." "sudo apt install fs-uae"
XDFTOOL=$(command -v xdftool || echo "$HOME/.local/bin/xdftool")
[ -x "$XDFTOOL" ] || stop "xdftool (amitools) manque." "pipx install amitools"

# ------------------------------------------------------------------ 1. les fichiers de la clé
etape "1. Fichiers de la clé"
mkdir -p "$THEA"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
FICHIERS=(THEA1200/Kickstarts/kick40068.A1200 thea1200_system.vhd thea1200_work.vhd)
if [ -f "$SOURCE" ]; then
    echo "   extraction de $SOURCE (environ 300 Mo, patience)"
    tar xzf "$SOURCE" -C "$TMP" "${FICHIERS[@]}" || stop "fichiers introuvables dans l'archive." "Attendus : ${FICHIERS[*]}"
    RACINE="$TMP"
elif [ -d "$SOURCE" ]; then
    RACINE="$SOURCE"
else
    stop "$SOURCE n'existe pas."
fi
for f in "${FICHIERS[@]}"; do [ -f "$RACINE/$f" ] || stop "absent : $f"; done
cp "$RACINE/THEA1200/Kickstarts/kick40068.A1200" "$THEA/kick40068.A1200"
SHA=$(sha1sum "$THEA/kick40068.A1200" | cut -d' ' -f1)
[ "$SHA" = "e21545723fe8374e91342617604f1b3d703094f1" ] \
    && echo "   Kickstart 3.1 (40.68) A1200 : empreinte correcte" \
    || rouge "   Kickstart : empreinte inattendue ($SHA), on continue quand même"

# ------------------------------------------------------------------ 2. VHD -> HDF
etape "2. Conversion des disques (VHD de la THEA1200 -> HDF de FS-UAE)"
# FS-UAE ne lit pas les VHD « dynamiques » de la THEA1200 : on les déplie en images brutes.
python3 -I - "$RACINE/thea1200_system.vhd" "$THEA/thea1200_system.hdf" \
              "$RACINE/thea1200_work.vhd"   "$THEA/thea1200_work.hdf" <<'PY'
import struct, sys
def vhd2hdf(src, dst):
    with open(src, 'rb') as f:
        data = f.read()
    pied = data[-512:]
    if pied[:8] != b'conectix':
        pied = data[:512]
    if pied[:8] != b'conectix':
        sys.exit(f"{src} : ce n'est pas un VHD")
    taille = struct.unpack('>Q', pied[48:56])[0]
    genre = struct.unpack('>I', pied[60:64])[0]
    with open(dst, 'wb') as out:
        if genre == 2:                                   # VHD fixe : données brutes + pied
            out.write(data[:taille]); return taille
        entete = data[struct.unpack('>Q', pied[16:24])[0]:][:1024]
        bat = struct.unpack('>Q', entete[16:24])[0]
        n = struct.unpack('>I', entete[28:32])[0]
        bloc = struct.unpack('>I', entete[32:36])[0]
        carte = ((bloc // 512) // 8 + 511) // 512 * 512  # bitmap de secteurs avant chaque bloc
        out.truncate(taille)
        for i in range(n):
            e = struct.unpack('>I', data[bat + 4 * i:bat + 4 * i + 4])[0]
            if e == 0xFFFFFFFF:
                continue                                 # bloc jamais écrit : reste à zéro
            p = e * 512 + carte
            out.seek(i * bloc); out.write(data[p:p + bloc])
    return taille
a = sys.argv[1:]
for src, dst in zip(a[0::2], a[1::2]):
    print(f"   {dst} : {vhd2hdf(src, dst) // (1024 * 1024)} Mo")
PY
"$XDFTOOL" "$THEA/thea1200_system.hdf" list S >/dev/null 2>&1 \
    || stop "le disque System converti ne se lit pas." "Vérifiez la clé ou l'archive."
vert "   disques convertis et lisibles"

# ------------------------------------------------------------------ 3. lancement automatique
etape "3. Lancement automatique du programme à tester (copie du Workbench seulement)"
# Au démarrage, la copie du Workbench regarde si DEV:lancer-thea existe (écrit par
# « make run-thea ») et l'exécute dans une fenêtre Shell. Sur la vraie THEA1200, DEV:
# n'existe pas : rien ne change.
"$XDFTOOL" "$THEA/thea1200_system.hdf" read S/user-startup "$TMP/user-startup" >/dev/null
if ! grep -q "BEGIN FanouAGA" "$TMP/user-startup"; then
    cat >> "$TMP/user-startup" <<'EOF'

;BEGIN FanouAGA (profil de développement de la tour, voir installer-thea.sh)
Assign >NIL: DEV: EXISTS
If NOT WARN
  If EXISTS DEV:lancer-thea
    Run >NIL: NewShell "CON:0/12/640/200/FanouAGA - test/CLOSE" FROM DEV:lancer-thea
  EndIf
EndIf
;END FanouAGA
EOF
    "$XDFTOOL" "$THEA/thea1200_system.hdf" delete S/user-startup >/dev/null
    "$XDFTOOL" "$THEA/thea1200_system.hdf" write "$TMP/user-startup" S/user-startup >/dev/null
fi
echo "   S:User-Startup de la copie complété"

# ------------------------------------------------------------------ 4. configuration FS-UAE
etape "4. Configuration FS-UAE"
mkdir -p "$TRV"
cat > "$THEA/thea-dev.fs-uae" <<EOF
# THEA1200 de Fanou dans FS-UAE (produit par FanouAGA/tools/installer-thea.sh)
# A1200 (68EC020 14 MHz, 2 Mo chip + 4 Mo fast pour le Workbench), Kickstart 3.1, Workbench de la clé,
# carte RTG uaegfx comme la THEA1200, dossier de travail de la tour en DEV:.
[fs-uae]
amiga_model = A1200
kickstart_file = $THEA/kick40068.A1200
hard_drive_0 = $THEA/thea1200_system.hdf
hard_drive_1 = $THEA/thea1200_work.hdf
hard_drive_2 = $TRV
hard_drive_2_label = DEV
graphics_card = uaegfx-z2
# 4 Mo de fast (Zorro II, la carte RTG prend le reste de la place) : sans elle, le Workbench RTG et son fond d'écran prennent
# toute la chip. Le jeu, lui, ne compte que sur les 2 Mo de chip.
fast_memory = 4096
joystick_port_1 = keyboard
floppy_drive_volume = 0
EOF
echo "   $THEA/thea-dev.fs-uae"

etape "Terminé"
vert "   Profil THEA1200 prêt dans $THEA"
echo "   Essai : cd $TRV/FanouAGA && make run-thea"
echo "   (quitter FS-UAE : F12 puis Q, ou fermer la fenêtre)"
