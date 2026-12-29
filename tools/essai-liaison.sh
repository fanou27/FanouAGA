#!/usr/bin/env bash
# =====================================================================================
#  FanouAGA - essai-liaison.sh : essayer fa_link et make send SANS matériel.
#  (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#  Relie le port série de la copie de la THEA1200 (FS-UAE) à un port série virtuel de la
#  tour (socat), et fait lancer fa_link au démarrage du Workbench.
#     bash tools/essai-liaison.sh            puis, dans un autre terminal :
#     make send FA_PORT=/tmp/fa_pc           (ou dans ReliquesRamsesAGA)
#  Il faut : socat (sudo apt install socat) et le profil THEA1200 (installer-thea.sh).
# =====================================================================================
set -euo pipefail
THEA="${THEA:-$HOME/amiga/thea}"
TRV="${TRV:-$(cd "$(dirname "$0")/../.." && pwd)}"
command -v socat >/dev/null || { echo "Il faut socat : sudo apt install socat"; exit 1; }
[ -f "$THEA/thea-dev.fs-uae" ] || { echo "Profil THEA1200 absent : bash tools/installer-thea.sh ..."; exit 1; }
make -C "$TRV/FanouAGA" build/fa_link >/dev/null

# deux ports série virtuels reliés : /tmp/fa_amiga (pour FS-UAE) <-> /tmp/fa_pc (pour make send)
socat pty,raw,echo=0,link=/tmp/fa_amiga pty,raw,echo=0,link=/tmp/fa_pc &
SOCAT=$!
trap 'kill $SOCAT 2>/dev/null' EXIT
sleep 1
sed '/^serial_port/d' "$THEA/thea-dev.fs-uae" > "$THEA/thea-serie.fs-uae"
echo "serial_port = /tmp/fa_amiga" >> "$THEA/thea-serie.fs-uae"
printf '; produit par essai-liaison.sh\nWait 15\nCD DEV:FanouAGA/build\nfa_link\n' > "$TRV/lancer-thea"
echo "FS-UAE démarre ; quand fa_link attend la tour, dans un autre terminal :"
echo "   cd $TRV/FanouAGA && make send FA_PORT=/tmp/fa_pc"
fs-uae "$THEA/thea-serie.fs-uae"
